// SPDX-License-Identifier: GPL-2.0-only
/* MV100 selector-based DFS, using SDK register definitions. Voltage is unchanged.
 * Frequencies are SDK nominal values; higher selectors require explicit opt-in; APLL is unchanged.
 */
#include <linux/cpufreq.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/mfd/syscon.h>
#include <linux/regmap.h>

static struct regmap *crg;
static unsigned int boot_max;
static unsigned int boot_rate;
static struct cpufreq_frequency_table mv100_freqs[] = {
    { .driver_data=7, .frequency=600000 },
    { .driver_data=1, .frequency=800000 },
    { .driver_data=0, .frequency=1000000 },
    { .frequency=CPUFREQ_TABLE_END },
};
static unsigned int mv100_get(unsigned int cpu)
{
    static const unsigned int rates[]={1000000,800000,0,1500000,24000,1200000,400000,600000};
    unsigned int val;
    if (regmap_read(crg,0x48,&val)) return 0;
    return rates[val&7];
}
static int mv100_target(struct cpufreq_policy *policy,unsigned int index)
{
    unsigned int sel=mv100_freqs[index].driver_data;
    int ret;
    if (mv100_freqs[index].frequency>boot_max) return -EINVAL;
    if (mv100_get(policy->cpu) == mv100_freqs[index].frequency)
        return 0;
    /* SDK: select software control, deassert trigger, set mux, trigger. */
    ret=regmap_update_bits(crg,0x48,BIT(9)|BIT(10),BIT(9));
    if (ret) return ret;
    ret=regmap_update_bits(crg,0x48,7,sel);
    if (ret) return ret;
    ret=regmap_update_bits(crg,0x48,BIT(10),BIT(10));
    if (ret) return ret;
    udelay(10);
    if (mv100_get(policy->cpu) != mv100_freqs[index].frequency)
        return -EIO;
    return 0;
}
static int mv100_policy_init(struct cpufreq_policy *policy)
{
    cpumask_copy(policy->cpus,cpu_possible_mask);
    cpufreq_generic_init(policy,mv100_freqs,1000000);
    return 0;
}
static struct cpufreq_driver mv100_driver={
    .name="hi3798mv100",
    .init=mv100_policy_init,
    .verify=cpufreq_generic_frequency_table_verify,
    .target_index=mv100_target,
    .get=mv100_get,
    .attr=cpufreq_generic_attr,
};
static int __init mv100_cpufreq_init(void)
{
    int i;
    if (!of_machine_is_compatible("hisilicon,hi3798mv100")) return -ENODEV;
    crg=syscon_regmap_lookup_by_compatible("hisilicon,hi3798mv100-crg");
    if (IS_ERR(crg)) return PTR_ERR(crg);
    boot_rate=mv100_get(0);
    if (boot_rate != 600000 && boot_rate != 800000 &&
        boot_rate != 1000000 && boot_rate != 1200000 &&
        boot_rate != 1500000) return -ENODEV;
    boot_max=min(boot_rate,1000000U);
    for(i=0;mv100_freqs[i].frequency!=CPUFREQ_TABLE_END;i++)
        if(mv100_freqs[i].frequency>boot_max) mv100_freqs[i].frequency=CPUFREQ_ENTRY_INVALID;
    pr_info("A312_CPUFREQ: nominal boot=%u cap=%u kHz; fixed voltage\n",
            boot_rate,boot_max);
    return cpufreq_register_driver(&mv100_driver);
}
module_init(mv100_cpufreq_init);
MODULE_LICENSE("GPL");
