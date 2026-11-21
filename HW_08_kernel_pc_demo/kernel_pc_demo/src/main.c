#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/version.h>
#include <linux/hrtimer.h>
#include "pc.h"

struct pc_ctx pc;
unsigned int fifo_size = 64;
unsigned int num_events = 200;
unsigned int interval_us = 1000;
unsigned int consumer_type = 0;

module_param(fifo_size, uint, 0444);
MODULE_PARM_DESC(fifo_size, "FIFO slots: power of two, 4..1024");
module_param(num_events, uint, 0444);
MODULE_PARM_DESC(num_events, "Producer attempts: 1..50000");
module_param(interval_us, uint, 0444);
MODULE_PARM_DESC(interval_us, "Producer interval in microseconds: 100..1000000");

void pc_clear_stats(void)
{
    unsigned long flags;

    atomic_set(&pc.produced, 0);
    atomic_set(&pc.dropped, 0);
    atomic_set(&pc.consumed, 0);
    spin_lock_irqsave(&pc.stats_spinlock, flags);
    pc.sum = 0;
    pc.last_value = 0;
    spin_unlock_irqrestore(&pc.stats_spinlock, flags);
    kfifo_reset(&pc.fifo);
}

void pc_stop_consumer(void)
{
    if (pc.wq) {
        flush_workqueue(pc.wq);
        destroy_workqueue(pc.wq);
        pc.wq = NULL;
    } else {
        tasklet_kill(&pc.tasklet);
    }
}

int pc_run_test(void)
{
    long waited;
    unsigned long timeout;
    int ret = 0;

    if (!mutex_trylock(&pc.control_lock))
        return -EBUSY;
    if (pc.running) {
        ret = -EBUSY;
        goto out;
    }
    pc.running = true;
    WRITE_ONCE(pc.stopping, false);
    pc.consumer_type = consumer_type;
    pc.last_consumer_type = consumer_type;
    pc_clear_stats();
    pc.last_run_result = -EINPROGRESS;

    if (pc.consumer_type == 1) {
        pc.wq = alloc_ordered_workqueue("pc_demo_wq", WQ_MEM_RECLAIM);
        if (!pc.wq) {
            ret = -ENOMEM;
            goto finish;
        }
    }

    hrtimer_start(&pc.timer, ns_to_ktime((u64)pc.interval_us * 1000),
                  HRTIMER_MODE_REL);
    /* Include a generous scheduler margin; cap arithmetic to LONG_MAX. */
    timeout = min_t(u64, (u64)pc.num_events * pc.interval_us / 1000 + 5000,
                    3600000ULL);
    waited = wait_event_timeout(pc.producer_wait,
                 atomic_read(&pc.produced) + atomic_read(&pc.dropped) >= pc.num_events,
                 msecs_to_jiffies(timeout) + 1);
    if (!waited)
        ret = -ETIMEDOUT;

    hrtimer_cancel(&pc.timer);
    WRITE_ONCE(pc.stopping, true);
    /* After the producer has stopped, consumers must drain the FIFO. */
    if (pc.consumer_type == 1 && pc.wq)
        queue_work(pc.wq, &pc.work);
    else if (pc.consumer_type == 0)
        tasklet_schedule(&pc.tasklet);
    pc_stop_consumer();
finish:
    pc.last_run_result = ret;
    pc.running = false;
out:
    mutex_unlock(&pc.control_lock);
    return ret;
}

int pc_reset_test(void)
{
    int ret = 0;

    /* Nonblocking lock: a synchronous run holds this lock until completion. */
    if (!mutex_trylock(&pc.control_lock))
        return -EBUSY;
    if (pc.running) {
        ret = -EBUSY;
        goto out;
    }
    hrtimer_cancel(&pc.timer);
    WRITE_ONCE(pc.stopping, true);
    pc_stop_consumer();
    pc_clear_stats();
    pc.last_run_result = 0;
out:
    mutex_unlock(&pc.control_lock);
    return ret;
}

static int __init pc_init(void)
{
    int ret;

    if (fifo_size < 4 || fifo_size > 1024 ||
        (fifo_size & (fifo_size - 1)) ||
        num_events < 1 || num_events > 50000 ||
        interval_us < 100 || interval_us > 1000000 ||
        consumer_type > 1)
        return -EINVAL;

    pc.fifo_size = fifo_size;
    pc.num_events = num_events;
    pc.interval_us = interval_us;
    pc.consumer_type = consumer_type;
    pc.last_consumer_type = consumer_type;
    mutex_init(&pc.control_lock);
    mutex_init(&pc.stats_lock);
    spin_lock_init(&pc.stats_spinlock);
    init_waitqueue_head(&pc.producer_wait);
    tasklet_init(&pc.tasklet, pc_tasklet_consumer, (unsigned long)&pc);
    INIT_WORK(&pc.work, pc_work_consumer);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 15, 0)
    hrtimer_setup(&pc.timer, pc_timer_callback,
                  CLOCK_MONOTONIC, HRTIMER_MODE_REL);
#else
    hrtimer_init(&pc.timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    pc.timer.function = pc_timer_callback;
#endif
    ret = kfifo_alloc(&pc.fifo, fifo_size, GFP_KERNEL);
    if (ret)
        return ret;
    pc_clear_stats();
    pc.ready = true;
    pr_info("kernel_pc_demo: loaded (fifo=%u events=%u interval=%uus consumer=%u)\n",
            fifo_size, num_events, interval_us, consumer_type);
    return 0;
}

static void __exit pc_exit(void)
{
    pc.ready = false;
    hrtimer_cancel(&pc.timer);
    WRITE_ONCE(pc.stopping, true);
    pc_stop_consumer();
    kfifo_free(&pc.fifo);
    pr_info("kernel_pc_demo: unloaded\n");
}

module_init(pc_init);
module_exit(pc_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("c0un7z3r0");
MODULE_DESCRIPTION("Producer/Consumer using hrtimer, kfifo, tasklet or workqueue");
