// SPDX-License-Identifier: GPL-2.0-only

#include <linux/clk.h>
#include <linux/clockchips.h>
#include <linux/clocksource.h>
#include <linux/cpu.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/irq.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/sched_clock.h>
#include "timer-sp.h"

#define MV100_CPUS 4

struct mv100_event {
    void __iomem *base;
    struct clock_event_device evt;
    char name[16];
};

static struct mv100_event mv100_events[MV100_CPUS];
static void __iomem *mv100_source;
static unsigned long mv100_rate;

static struct mv100_event *
mv100_from_evt(struct clock_event_device *evt)
{
    return container_of(evt, struct mv100_event, evt);
}

static int mv100_shutdown(struct clock_event_device *evt)
{
    void __iomem *b = mv100_from_evt(evt)->base;

    writel(0, b + TIMER_CTRL);
    writel(1, b + TIMER_INTCLR);

    return 0;
}

static int mv100_periodic(struct clock_event_device *evt)
{
    void __iomem *b = mv100_from_evt(evt)->base;

    mv100_shutdown(evt);

    writel(DIV_ROUND_CLOSEST(mv100_rate, HZ),
           b + TIMER_LOAD);

    writel(TIMER_CTRL_32BIT | TIMER_CTRL_IE |
           TIMER_CTRL_PERIODIC | TIMER_CTRL_ENABLE,
           b + TIMER_CTRL);

    return 0;
}

static int mv100_next(unsigned long delta,
                      struct clock_event_device *evt)
{
    void __iomem *b = mv100_from_evt(evt)->base;

    mv100_shutdown(evt);

    writel(delta, b + TIMER_LOAD);

    writel(TIMER_CTRL_32BIT | TIMER_CTRL_IE |
           TIMER_CTRL_ONESHOT | TIMER_CTRL_ENABLE,
           b + TIMER_CTRL);

    return 0;
}

static irqreturn_t mv100_irq(int irq, void *data)
{
    struct mv100_event *t = data;

    if (!(readl(t->base + TIMER_MIS) & 1))
        return IRQ_NONE;

    writel(1, t->base + TIMER_INTCLR);

    t->evt.event_handler(&t->evt);

    return IRQ_HANDLED;
}

static int mv100_starting(unsigned int cpu)
{
    struct mv100_event *t = &mv100_events[cpu];
    int ret;

    mv100_shutdown(&t->evt);

    ret = irq_force_affinity(
        t->evt.irq, cpumask_of(cpu)
    );

    if (ret)
        panic("A312 timer affinity cpu%u: %d", cpu, ret);

    enable_irq(t->evt.irq);

    clockevents_config_and_register(
        &t->evt, mv100_rate, 0x100, 0x7fffffff
    );

    pr_info("A312_TIMER_CPU%u=REGISTERED irq=%d\n",
            cpu, t->evt.irq);

    return 0;
}

static int mv100_dying(unsigned int cpu)
{
    struct mv100_event *t = &mv100_events[cpu];

    mv100_shutdown(&t->evt);

    disable_irq_nosync(t->evt.irq);

    return 0;
}

static u64 notrace mv100_sched_read(void)
{
    return ~readl_relaxed(mv100_source + TIMER_VALUE);
}

static int __init mv100_timer_init(struct device_node *np)
{
    struct clk *clk;
    unsigned int cpu, ready = 0;
    int ret;

    if (nr_cpu_ids != MV100_CPUS ||
        num_possible_cpus() != MV100_CPUS)
        return -EINVAL;

    clk = of_clk_get(np, 0);

    if (IS_ERR(clk))
        return PTR_ERR(clk);

    ret = clk_prepare_enable(clk);

    if (ret)
        goto put_clk;

    mv100_rate = clk_get_rate(clk);

    if (mv100_rate != 24000000) {
        ret = -EINVAL;
        goto disable_clk;
    }

    mv100_source = of_iomap(np, 0);

    if (!mv100_source) {
        ret = -ENOMEM;
        goto disable_clk;
    }

    for (cpu = 0; cpu < MV100_CPUS; cpu++) {

        struct mv100_event *t = &mv100_events[cpu];
        unsigned int irq;

        t->base = of_iomap(np, cpu + 1);

        if (!t->base) {
            ret = -ENOMEM;
            goto cleanup;
        }

        irq = irq_of_parse_and_map(np, cpu);

        if (!irq) {
            iounmap(t->base);
            ret = -EINVAL;
            goto cleanup;
        }

        snprintf(t->name, sizeof(t->name),
                 "a312-tick%u", cpu);

        t->evt.name = t->name;
        t->evt.irq = irq;
        t->evt.cpumask = cpumask_of(cpu);
        t->evt.rating = 450;

        t->evt.features =
            CLOCK_EVT_FEAT_PERIODIC |
            CLOCK_EVT_FEAT_ONESHOT;

        t->evt.set_next_event = mv100_next;
        t->evt.set_state_shutdown = mv100_shutdown;
        t->evt.set_state_periodic = mv100_periodic;
        t->evt.set_state_oneshot = mv100_shutdown;
        t->evt.tick_resume = mv100_shutdown;

        mv100_shutdown(&t->evt);

        irq_set_status_flags(irq, IRQ_NOAUTOEN);

        ret = request_irq(
            irq,
            mv100_irq,
            IRQF_TIMER | IRQF_NOBALANCING,
            t->name,
            t
        );

        if (ret) {
            irq_clear_status_flags(irq, IRQ_NOAUTOEN);
            irq_dispose_mapping(irq);
            iounmap(t->base);
            goto cleanup;
        }

        ready++;
    }

    writel(0, mv100_source + TIMER_CTRL);
    writel(1, mv100_source + TIMER_INTCLR);
    writel(0xffffffff, mv100_source + TIMER_LOAD);

    writel(
        TIMER_CTRL_32BIT |
        TIMER_CTRL_PERIODIC |
        TIMER_CTRL_ENABLE,
        mv100_source + TIMER_CTRL
    );

    {
        u32 first = readl(mv100_source + TIMER_VALUE);
        unsigned int tries;

        for (tries = 0; tries < 10000; tries++) {

            if (readl(mv100_source + TIMER_VALUE)
                != first)
                break;

            cpu_relax();
        }

        if (tries == 10000) {

            pr_err("A312_TIMER_COUNTER_STALLED\n");

            writel(0, mv100_source + TIMER_CTRL);

            ret = -EIO;
            goto cleanup;
        }
    }

    ret = clocksource_mmio_init(
        mv100_source + TIMER_VALUE,
        "a312-mv100",
        mv100_rate,
        300,
        32,
        clocksource_mmio_readl_down
    );

    if (ret) {
        writel(0, mv100_source + TIMER_CTRL);
        goto cleanup;
    }

    sched_clock_register(
        mv100_sched_read, 32, mv100_rate
    );

    pr_info("A312_TIMER_CLOCKSOURCE=REGISTERED rate=%lu\n",
            mv100_rate);

    ret = cpuhp_setup_state(
        CPUHP_AP_A312_TIMER_STARTING,
        "clockevents/a312:starting",
        mv100_starting,
        mv100_dying
    );

    if (ret)
        panic("A312 timer hotplug setup: %d", ret);

    return 0;

cleanup:

    while (ready) {

        struct mv100_event *t =
            &mv100_events[--ready];

        free_irq(t->evt.irq, t);

        irq_clear_status_flags(
            t->evt.irq, IRQ_NOAUTOEN
        );

        irq_dispose_mapping(t->evt.irq);

        iounmap(t->base);
    }

    iounmap(mv100_source);

disable_clk:

    clk_disable_unprepare(clk);

put_clk:

    clk_put(clk);

    pr_err("A312_TIMER_INIT_FAIL=%d\n", ret);

    return ret;
}

TIMER_OF_DECLARE(
    a312_mv100,
    "hisilicon,hi3798mv100-a312-timer",
    mv100_timer_init
);
