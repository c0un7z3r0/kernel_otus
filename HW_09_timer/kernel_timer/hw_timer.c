// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/moduleparam.h>
#include <linux/spinlock.h>

#define DEFAULT_INTERVAL_MS 30000U
#define MAX_RUNTIME_MS 300000U

static struct timer_list hello_timer;
static DEFINE_SPINLOCK(timer_lock);
static unsigned long start_time;
static unsigned long end_time;
static unsigned long next_time;
static unsigned int interval_ms = DEFAULT_INTERVAL_MS;
static bool active;

/* Called with timer_lock held. */
static void schedule_next(unsigned long expires)
{
	if (time_after(expires, end_time)) {
		next_time = expires;
		timer_delete(&hello_timer);
		return;
	}

	next_time = expires;
	mod_timer(&hello_timer, expires);
}

static int interval_set(const char *val, const struct kernel_param *kp)
{
	unsigned int new_interval;
	unsigned long flags;
	unsigned long now;
	int ret;

	ret = kstrtouint(val, 10, &new_interval);
	if (ret)
		return ret;
	if (!new_interval || new_interval > MAX_RUNTIME_MS)
		return -EINVAL;

	spin_lock_irqsave(&timer_lock, flags);
	interval_ms = new_interval;
	now = jiffies;
	if (active && time_before(now, end_time))
		schedule_next(now + msecs_to_jiffies(interval_ms));
	spin_unlock_irqrestore(&timer_lock, flags);

	return 0;
}

static const struct kernel_param_ops interval_ops = {
	.set = interval_set,
	.get = param_get_uint,
};

module_param_cb(interval_ms, &interval_ops, &interval_ms, 0644);
MODULE_PARM_DESC(interval_ms, "Timer interval in milliseconds");

static void hello_timer_callback(struct timer_list *timer)
{
	unsigned long flags;
	unsigned long now;
	unsigned long next;
	unsigned long period;

	spin_lock_irqsave(&timer_lock, flags);
	now = jiffies;
	if (!active || time_after(now, end_time) ||
	    time_before(now, next_time))
		goto out;

	pr_info("min=%d: Hello, timer!\n",
		(int)(jiffies_to_msecs(now - start_time) / 60000U));

	period = msecs_to_jiffies(interval_ms);
	next = next_time + period;
	if (time_before_eq(next, now))
		next += ((now - next) / period + 1) * period;
	schedule_next(next);
out:
	spin_unlock_irqrestore(&timer_lock, flags);
}

static int __init hw_timer_init(void)
{
	unsigned long flags;

	timer_setup(&hello_timer, hello_timer_callback, 0);
	spin_lock_irqsave(&timer_lock, flags);
	start_time = jiffies;
	end_time = start_time + msecs_to_jiffies(MAX_RUNTIME_MS);
	active = true;
	schedule_next(start_time + msecs_to_jiffies(interval_ms));
	spin_unlock_irqrestore(&timer_lock, flags);
	pr_info("hw_timer: module loaded\n");
	return 0;
}

static void __exit hw_timer_exit(void)
{
	unsigned long flags;

	spin_lock_irqsave(&timer_lock, flags);
	active = false;
	spin_unlock_irqrestore(&timer_lock, flags);
	timer_shutdown_sync(&hello_timer);
	pr_info("hw_timer: module unloaded\n");
}

module_init(hw_timer_init);
module_exit(hw_timer_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("c0un7z3r0");
MODULE_DESCRIPTION("Periodic kernel timer with configurable interval");
