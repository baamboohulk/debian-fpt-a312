// SPDX-License-Identifier: GPL-2.0-only
/* A312 MV100 USB3 host glue; initialization based on the MV100 SDK. */
#include <linux/bitops.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/reset.h>
#include <linux/slab.h>

#define ISO_MASK BIT(26)
#define REF_MASK GENMASK(10, 8)
#define EYE_MASK (GENMASK(30, 8) | GENMASK(3, 0))

struct mv100_usb3 {
    struct device *dev;
    struct regmap *peri, *crg;
    struct reset_control *ctrl, *por, *port;
    struct clk_bulk_data *clks;
    int nclks;
    bool enabled;
    unsigned int iso, ref, eye;
};

static struct regmap *get_map(const char *path)
{
    struct device_node *np = of_find_node_by_path(path);
    struct regmap *m;

    if (!np)
        return ERR_PTR(-ENODEV);

    m = syscon_node_to_regmap(np);

    of_node_put(np);

    return m;
}

static void mv100_usb3_off(void *data)
{
    struct mv100_usb3 *p = data;

    reset_control_assert(p->ctrl);
    reset_control_assert(p->port);
    reset_control_assert(p->por);

    if (p->enabled)
        clk_bulk_disable_unprepare(p->nclks, p->clks);

    regmap_update_bits(p->peri, 0x138, EYE_MASK, p->eye);
    regmap_update_bits(p->crg, 0x194, REF_MASK, p->ref);
    regmap_update_bits(p->peri, 0x8, ISO_MASK, p->iso);
}

static int mv100_usb3_probe(struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;
    struct mv100_usb3 *p;
    struct resource *res;
    void __iomem *base;
    u32 id, v;
    int ret;

    if (!of_machine_is_compatible("hisilicon,hi3798mv100"))
        return -ENODEV;

    res = platform_get_resource(pdev, IORESOURCE_MEM, 0);

    if (!res || res->start != 0xf98a0000 ||
        resource_size(res) != 0x10000)
        return -EINVAL;

    p = devm_kzalloc(dev, sizeof(*p), GFP_KERNEL);

    if (!p)
        return -ENOMEM;

    p->dev = dev;

    p->peri = get_map("/soc/peripheral-controller@f8a20000");
    p->crg = get_map("/soc/clock-controller@f8a22000");

    if (IS_ERR(p->peri)) return PTR_ERR(p->peri);
    if (IS_ERR(p->crg)) return PTR_ERR(p->crg);

    p->ctrl = devm_reset_control_get_exclusive(dev, "ctrl");
    p->por = devm_reset_control_get_exclusive(dev, "por");
    p->port = devm_reset_control_get_exclusive(dev, "port");

    if (IS_ERR(p->ctrl)) return PTR_ERR(p->ctrl);
    if (IS_ERR(p->por)) return PTR_ERR(p->por);
    if (IS_ERR(p->port)) return PTR_ERR(p->port);

    p->nclks = devm_clk_bulk_get_all(dev, &p->clks);

    if (p->nclks < 0) return p->nclks;
    if (p->nclks != 10) return -EINVAL;

    ret = regmap_read(p->peri, 0x8, &p->iso);
    if (ret) return ret;

    ret = regmap_read(p->crg, 0x194, &p->ref);
    if (ret) return ret;

    ret = regmap_read(p->peri, 0x138, &p->eye);
    if (ret) return ret;

    ret = devm_add_action_or_reset(dev, mv100_usb3_off, p);
    if (ret) return ret;

    ret = reset_control_assert(p->ctrl);
    if (ret) return ret;

    ret = reset_control_assert(p->por);
    if (ret) return ret;

    ret = reset_control_assert(p->port);
    if (ret) return ret;

    ret = regmap_update_bits(p->peri, 0x8, ISO_MASK, 0);
    if (ret) return ret;

    ret = regmap_update_bits(p->crg, 0x194, REF_MASK, BIT(10));
    if (ret) return ret;

    ret = clk_bulk_prepare_enable(p->nclks, p->clks);
    if (ret) return ret;

    p->enabled = true;

    msleep(5);

    ret = reset_control_deassert(p->ctrl);
    if (ret) return ret;

    msleep(5);

    /* Temporary mapping, released before the xHCI child owns the region. */

    base = of_iomap(dev->of_node, 0);

    if (!base) return -ENOMEM;

    id = readl(base + 0xc120);

    if ((id & 0xffff0000) != 0x55330000) {

        dev_err(dev, "unexpected DWC3 ID %08x\n", id);

        ret = -ENODEV;

        goto unmap;
    }

    v = readl(base + 0xc2c0);

    writel(v | BIT(31), base + 0xc2c0);

    v = readl(base + 0xc200);

    writel(v & ~(BIT(3) | BIT(4)), base + 0xc200);

    msleep(1);

    v = readl(base + 0xc110);

    writel((v & ~GENMASK(13,12)) | BIT(12), base + 0xc110);

    ret = reset_control_deassert(p->por);

    if (ret) goto unmap;

    msleep(5);

    ret = reset_control_deassert(p->port);

    if (ret) goto unmap;

    v = readl(base + 0xc2c0);

    writel(v & ~(BIT(17) | BIT(31)), base + 0xc2c0);

    msleep(5);

    writel(0x23100000, base + 0xc108);
    writel(0x23100000, base + 0xc10c);

    msleep(1);

    ret = regmap_update_bits(p->peri, 0x138, EYE_MASK, 0x7381560d);

unmap:

    iounmap(base);

    if (ret) return ret;

    dev_info(dev, "A312 USB3 initialization done, DWC3 ID %08x\n", id);

    return devm_of_platform_populate(dev);
}

static const struct of_device_id mv100_usb3_of[] = {
    { .compatible = "ifk,a312-mv100-usb3-host" }, { }
};

MODULE_DEVICE_TABLE(of, mv100_usb3_of);

static struct platform_driver mv100_usb3_driver = {
    .probe = mv100_usb3_probe,
    .driver = {
        .name = "a312-mv100-usb3",
        .of_match_table = mv100_usb3_of
    },
};

module_platform_driver(mv100_usb3_driver);

MODULE_LICENSE("GPL");
