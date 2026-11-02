#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/math64.h>
#include "sync_demo.h"

/* ---------------- num_threads ---------------- */
static int num_threads_set(const char *val, const struct kernel_param *kp)
{
    unsigned int v;
    int ret = kstrtouint(val, 10, &v);
    if (ret)
        return ret;
    if (v < SD_MIN_THREADS || v > SD_MAX_THREADS)
        return -EINVAL;
    if (atomic_read(&g_ctx->running))
        return -EBUSY;
    g_ctx->num_threads = v;
    return 0;
}
static int num_threads_get(char *buf, const struct kernel_param *kp)
{
    return scnprintf(buf, PAGE_SIZE, "%u\n", g_ctx->num_threads);
}
static const struct kernel_param_ops num_threads_ops = {
    .set = num_threads_set,
    .get = num_threads_get,
};
module_param_cb(num_threads, &num_threads_ops, NULL, 0644);
MODULE_PARM_DESC(num_threads, "Number of worker kthreads (1..32), default 4");

/* ---------------- iterations ---------------- */
static int iterations_set(const char *val, const struct kernel_param *kp)
{
    unsigned int v;
    int ret = kstrtouint(val, 10, &v);
    if (ret)
        return ret;
    if (v < SD_MIN_ITERS || v > SD_MAX_ITERS)
        return -EINVAL;
    if (atomic_read(&g_ctx->running))
        return -EBUSY;
    g_ctx->iterations = v;
    return 0;
}
static int iterations_get(char *buf, const struct kernel_param *kp)
{
    return scnprintf(buf, PAGE_SIZE, "%u\n", g_ctx->iterations);
}
static const struct kernel_param_ops iterations_ops = {
    .set = iterations_set,
    .get = iterations_get,
};
module_param_cb(iterations, &iterations_ops, NULL, 0644);
MODULE_PARM_DESC(iterations, "Iterations per thread (1..1000000), default 1000");

/* ---------------- lock_type ---------------- */
static int lock_type_set(const char *val, const struct kernel_param *kp)
{
    unsigned int v;
    int ret = kstrtouint(val, 10, &v);
    if (ret)
        return ret;
    if (v > 2)
        return -EINVAL;
    if (atomic_read(&g_ctx->running))
        return -EBUSY;
    g_ctx->lock_type = v;
    return 0;
}
static int lock_type_get(char *buf, const struct kernel_param *kp)
{
    return scnprintf(buf, PAGE_SIZE, "%u\n", g_ctx->lock_type);
}
static const struct kernel_param_ops lock_type_ops = {
    .set = lock_type_set,
    .get = lock_type_get,
};
module_param_cb(lock_type, &lock_type_ops, NULL, 0644);
MODULE_PARM_DESC(lock_type, "0=spinlock, 1=mutex, 2=semaphore");

/* ---------------- run ---------------- */
static int run_set(const char *val, const struct kernel_param *kp)
{
    unsigned int v;
    int ret = kstrtouint(val, 10, &v);
    if (ret)
        return ret;
    if (v == 0)
        return 0;

    ret = sd_run_test(g_ctx);
    if (ret)
        return ret;
    return 0;
}
static int run_get(char *buf, const struct kernel_param *kp)
{
    return scnprintf(buf, PAGE_SIZE, "%d\n", atomic_read(&g_ctx->running));
}
static const struct kernel_param_ops run_ops = {
    .set = run_set,
    .get = run_get,
};
module_param_cb(run, &run_ops, NULL, 0200);
MODULE_PARM_DESC(run, "Write 1 to run the test with current parameters");

/* ---------------- result ---------------- */
static int result_get(char *buf, const struct kernel_param *kp)
{
    struct sync_ctx *ctx = g_ctx;
    const char *status = (ctx->last_run_result == 0) ? "ok" : "error";

    return scnprintf(buf, PAGE_SIZE,
                     "counter=%lld threads=%u iterations=%u lock=%s %s\n",
                     ctx->shared_counter, ctx->num_threads, ctx->iterations,
                     sd_lock_name(ctx->lock_type), status);
}
static const struct kernel_param_ops result_ops = {
    .get = result_get,
};
module_param_cb(result, &result_ops, NULL, 0444);
MODULE_PARM_DESC(result, "Last run result string");

/* ---------------- stats ---------------- */
static int stats_get(char *buf, const struct kernel_param *kp)
{
    struct sync_ctx *ctx = g_ctx;
    s64 total_ns = ktime_to_ns(ctx->total_wait_time);
    unsigned int cnt = ctx->contention_count;
    s64 avg = cnt ? div_s64(total_ns, cnt) : 0;

    return scnprintf(buf, PAGE_SIZE,
                     "contention=%u total_wait_ns=%lld avg_wait_ns=%lld\n",
                     cnt, total_ns, avg);
}
static const struct kernel_param_ops stats_ops = {
    .get = stats_get,
};
module_param_cb(stats, &stats_ops, NULL, 0444);
MODULE_PARM_DESC(stats, "Last run wait statistics");

/* ---------------- reset ---------------- */
static int reset_set(const char *val, const struct kernel_param *kp)
{
    unsigned int v;
    int ret = kstrtouint(val, 10, &v);
    if (ret)
        return ret;
    if (v == 0)
        return 0;
    if (atomic_read(&g_ctx->running))
        return -EBUSY;
    sd_reset(g_ctx);
    return 0;
}
static const struct kernel_param_ops reset_ops = {
    .set = reset_set,
};
module_param_cb(reset, &reset_ops, NULL, 0200);
MODULE_PARM_DESC(reset, "Write 1 to reset counter and statistics");
