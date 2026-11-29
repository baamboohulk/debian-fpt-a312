// SPDX-License-Identifier: GPL-2.0-only

#include <linux/module.h>
#include <linux/device.h>
#include <linux/delay.h>
#include <linux/hwmon.h>
#include <linux/mfd/syscon.h>
#include <linux/regmap.h>
#include <linux/mutex.h>
#include <linux/of.h>

#define PMC10 0x1028
#define PMC12 0x1030
#define PMC13 0x1034

#define SENSOR_ENABLE 0x07200000

static struct regmap *pmc;
static struct device *parent;
static struct device *hwmon;

static DEFINE_MUTEX(sensor_lock);

static unsigned int original_ctrl;
static bool ctrl_changed;

static int read_sample(unsigned int *avg)
{
    unsigned int a, b, ctrl;
    unsigned int sum = 0;
    unsigned int v;
    int i, ret;

    ret = regmap_read(pmc, PMC10, &ctrl);
    if (ret)
        return ret;

    if (ctrl != SENSOR_ENABLE)
        return -EIO;

    ret = regmap_read(pmc, PMC12, &a);
    if (ret)
        return ret;

    ret = regmap_read(pmc, PMC13, &b);
    if (ret)
        return ret;

    for (i = 0; i < 4; i++) {
        v = (a >> (8 * i)) & 0xff;

        if (v == 0 || v == 255)
            return -EAGAIN;

        sum += v;

        v = (b >> (8 * i)) & 0xff;

        if (v == 0 || v == 255)
            return -EAGAIN;

        sum += v;
    }

    *avg = sum / 8;

    return 0;
}

static int temperature(long *val)
{
    unsigned int avg;
    int ret;

    mutex_lock(&sensor_lock);

    ret = read_sample(&avg);

    if (!ret)
        *val = ((long)(avg * 180 / 255) - 40) * 1000;

    mutex_unlock(&sensor_lock);

    return ret;
}

static umode_t sensor_visible(
    const void *data,
    enum hwmon_sensor_types type,
    u32 attr, int channel)
{
    if (type != hwmon_temp || channel != 0)
        return 0;

    if (attr == hwmon_temp_input ||
        attr == hwmon_temp_label)
        return 0444;

    return 0;
}

static int sensor_read(
    struct device *dev,
    enum hwmon_sensor_types type,
    u32 attr, int channel, long *val)
{
    if (type != hwmon_temp ||
        attr != hwmon_temp_input ||
        channel != 0)
        return -EOPNOTSUPP;

    return temperature(val);
}

static int sensor_read_string(
    struct device *dev,
    enum hwmon_sensor_types type,
    u32 attr, int channel,
    const char **str)
{
    if (type != hwmon_temp ||
        attr != hwmon_temp_label ||
        channel != 0)
        return -EOPNOTSUPP;

    *str = "SoC uncalibrated";

    return 0;
}

static ssize_t adc_average_show(
    struct device *dev,
    struct device_attribute *attr,
    char *buf)
{
    unsigned int avg;
    int ret;

    mutex_lock(&sensor_lock);

    ret = read_sample(&avg);

    mutex_unlock(&sensor_lock);

    if (ret)
        return ret;

    return sysfs_emit(buf, "%u\n", avg);
}

static DEVICE_ATTR_RO(adc_average);

static struct attribute *sensor_attrs[] = {
    &dev_attr_adc_average.attr,
    NULL
};

ATTRIBUTE_GROUPS(sensor);

static const struct hwmon_ops sensor_ops = {
    .is_visible = sensor_visible,
    .read = sensor_read,
    .read_string = sensor_read_string,
};

static const struct hwmon_channel_info * const sensor_info[] = {
    HWMON_CHANNEL_INFO(
        temp,
        HWMON_T_INPUT | HWMON_T_LABEL
    ),
    NULL
};

static const struct hwmon_chip_info sensor_chip = {
    .ops = &sensor_ops,
    .info = sensor_info,
};

static void restore_control(void)
{
    unsigned int value;
    int ret;

    ret = regmap_read(pmc, PMC10, &value);

    if (ret || value != SENSOR_ENABLE) {
        pr_err("A312_TSENSOR_RESTORE=REVIEW_REQUIRED\n");
        return;
    }

    if (ctrl_changed) {

        ret = regmap_write(
            pmc, PMC10, original_ctrl
        );

        if (ret) {
            pr_err("A312_TSENSOR_RESTORE=FAIL\n");
            return;
        }
    }

    ret = regmap_read(pmc, PMC10, &value);

    if (!ret && value == original_ctrl)
        pr_info("A312_TSENSOR_RESTORE=PASS\n");
    else
        pr_err("A312_TSENSOR_RESTORE=FAIL\n");
}

static int __init sensor_init(void)
{
    unsigned int avg;
    int ret;

    if (!of_machine_is_compatible(
            "hisilicon,hi3798mv100"))
        return -ENODEV;

    pmc = syscon_regmap_lookup_by_compatible(
        "hisilicon,hi3798mv100-crg"
    );

    if (IS_ERR(pmc))
        return PTR_ERR(pmc);

    ret = regmap_read(
        pmc, PMC10, &original_ctrl
    );

    if (ret)
        return ret;

    pr_info("A312_TSENSOR_CTRL_BEFORE=%08x\n",
            original_ctrl);

    if (original_ctrl != 0 &&
        original_ctrl != SENSOR_ENABLE) {

        pr_err("A312_TSENSOR_UNKNOWN_CTRL=STOP\n");

        return -EBUSY;
    }

    if (original_ctrl == 0) {

        ret = regmap_write(
            pmc, PMC10, SENSOR_ENABLE
        );

        if (ret)
            return ret;

        ctrl_changed = true;
    }

    msleep(150);

    ret = read_sample(&avg);

    if (ret)
        goto restore;

    pr_info("A312_TSENSOR_INITIAL_ADC=%u\n", avg);

    parent = root_device_register(
        "a312-tsensor-probe"
    );

    if (IS_ERR(parent)) {
        ret = PTR_ERR(parent);
        goto restore;
    }

    hwmon = hwmon_device_register_with_info(
        parent,
        "a312_tsensor_probe",
        NULL,
        &sensor_chip,
        sensor_groups
    );

    if (IS_ERR(hwmon)) {

        ret = PTR_ERR(hwmon);

        root_device_unregister(parent);

        goto restore;
    }

    pr_info("A312_TSENSOR_HWMON=REGISTERED\n");

    return 0;

restore:
    restore_control();

    return ret;
}

static void __exit sensor_exit(void)
{
    hwmon_device_unregister(hwmon);

    root_device_unregister(parent);

    restore_control();
}

module_init(sensor_init);
module_exit(sensor_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("A312 MV100 uncalibrated temperature probe");
