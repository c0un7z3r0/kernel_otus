#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>
#include "pc.h"

static int pc_parse_one(const char *val)
{
    unsigned int n;
    int ret = kstrtouint(val, 0, &n);

    if (ret)
        return ret;
    return n == 1 ? 0 : -EINVAL;
}

static int pc_run_set(const char *val, const struct kernel_param *kp)
{
    int ret = pc_parse_one(val);
    if (ret)
        return ret;
    if (!pc.ready)
        return -ENODEV;
    return pc_run_test();
}

static int pc_reset_set(const char *val, const struct kernel_param *kp)
{
    int ret = pc_parse_one(val);
    if (ret)
        return ret;
    return pc.ready ? pc_reset_test() : -ENODEV;
}

static int pc_type_set(const char *val, const struct kernel_param *kp)
{
    unsigned int n;
    int ret = kstrtouint(val, 0, &n);

    if (ret)
        return ret;
    if (n > 1)
        return -EINVAL;
    if (!pc.ready) {
        consumer_type = n;
        return 0;
    }
    if (!mutex_trylock(&pc.control_lock))
        return -EBUSY;
    if (pc.running)
        ret = -EBUSY;
    else
        consumer_type = n;
    mutex_unlock(&pc.control_lock);
    return ret;
}

static int pc_result_get(char *buf, const struct kernel_param *kp)
{
    unsigned int p = atomic_read(&pc.produced);
    unsigned int c = atomic_read(&pc.consumed);
    unsigned int d = atomic_read(&pc.dropped);
    const char *type = READ_ONCE(pc.last_consumer_type) ? "workqueue" : "tasklet";
    int status = READ_ONCE(pc.last_run_result);

    if (status == -EINPROGRESS)
        return scnprintf(buf, PAGE_SIZE, "produced=%u consumed=%u dropped=%u consumer=%s running\n",
                         p, c, d, type);
    if (status < 0)
        return scnprintf(buf, PAGE_SIZE, "produced=%u consumed=%u dropped=%u consumer=%s error=%d\n",
                         p, c, d, type, status);
    if (c < p)
        return scnprintf(buf, PAGE_SIZE, "produced=%u consumed=%u dropped=%u consumer=%s warn: lost=%u\n",
                         p, c, d, type, p - c);
    return scnprintf(buf, PAGE_SIZE, "produced=%u consumed=%u dropped=%u consumer=%s ok\n",
                     p, c, d, type);
}

static int pc_stats_get(char *buf, const struct kernel_param *kp)
{
    unsigned long flags;
    unsigned int p, c, d, last;
    u64 sum;

    spin_lock_irqsave(&pc.stats_spinlock, flags);
    p = atomic_read(&pc.produced);
    c = atomic_read(&pc.consumed);
    d = atomic_read(&pc.dropped);
    sum = pc.sum;
    last = pc.last_value;
    spin_unlock_irqrestore(&pc.stats_spinlock, flags);
    return scnprintf(buf, PAGE_SIZE,
                     "produced=%u consumed=%u dropped=%u sum=%llu last=%u avg=%llu\n",
                     p, c, d, (unsigned long long)sum, last,
                     (unsigned long long)(c ? sum / c : 0));
}

static const struct kernel_param_ops run_ops = { .set = pc_run_set };
static const struct kernel_param_ops reset_ops = { .set = pc_reset_set };
static const struct kernel_param_ops type_ops = { .set = pc_type_set };
static const struct kernel_param_ops result_ops = { .get = pc_result_get };
static const struct kernel_param_ops stats_ops = { .get = pc_stats_get };

module_param_cb(run, &run_ops, NULL, 0200);
module_param_cb(reset, &reset_ops, NULL, 0200);
module_param_cb(consumer_type, &type_ops, &consumer_type, 0200);
module_param_cb(result, &result_ops, NULL, 0444);
module_param_cb(stats, &stats_ops, NULL, 0444);
