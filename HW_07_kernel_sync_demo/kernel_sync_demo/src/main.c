#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include "sync_demo.h"

static struct sync_ctx ctx_storage = {
    .num_threads     = 4,
    .iterations      = 1000,
    .lock_type       = 0,
    .shared_counter  = 0,
    .total_wait_time = 0,
    .contention_count = 0,
    .threads         = NULL,
    .args            = NULL,
    .threads_done    = ATOMIC_INIT(0),
    .running         = ATOMIC_INIT(0),
    .last_run_result = 0,
};
struct sync_ctx *g_ctx = &ctx_storage;

int sd_run_test(struct sync_ctx *ctx)
{
    unsigned int i;
    int ret = SD_OK;

    /* Атомарно «занять» флаг running: если уже 1 — EBUSY */
    if (atomic_cmpxchg(&ctx->running, 0, 1) != 0)
        return SD_BUSY;

    if (ctx->num_threads < SD_MIN_THREADS || ctx->num_threads > SD_MAX_THREADS) {
        ret = SD_INVALID;
        goto out;
    }
    if (ctx->iterations < SD_MIN_ITERS || ctx->iterations > SD_MAX_ITERS) {
        ret = SD_INVALID;
        goto out;
    }
    if (ctx->lock_type > 2) {
        ret = SD_INVALID;
        goto out;
    }

    /* Инициализация примитивов */
    spin_lock_init(&ctx->slock);
    mutex_init(&ctx->mlock);
    sema_init(&ctx->sem, 1);

    /* Сброс состояния */
    ctx->shared_counter   = 0;
    ctx->total_wait_time  = 0;
    ctx->contention_count = 0;
    atomic_set(&ctx->threads_done, 0);

    ctx->threads = kcalloc(ctx->num_threads, sizeof(*ctx->threads), GFP_KERNEL);
    ctx->args    = kcalloc(ctx->num_threads, sizeof(*ctx->args),    GFP_KERNEL);
    if (!ctx->threads || !ctx->args) {
        ret = SD_NOMEM;
        goto free_arrays;
    }

    /* Создание потоков */
    for (i = 0; i < ctx->num_threads; i++) {
        struct task_struct *t;

        ctx->args[i].ctx         = ctx;
        ctx->args[i].thread_id   = i;
        ctx->args[i].wait_time   = 0;
        ctx->args[i].contentions = 0;

        t = kthread_create(sd_worker_fn, &ctx->args[i], "sd_worker/%u", i);
        if (IS_ERR(t)) {
            ret = PTR_ERR(t);
            pr_err("kernel_sync_demo: kthread_create(%u) failed: %d\n", i, ret);
            /* Останавливаем уже запущенные */
            while (i--) {
                kthread_stop(ctx->threads[i]);
                ctx->threads[i] = NULL;
            }
            goto free_arrays;
        }
        ctx->threads[i] = t;
        wake_up_process(t);
    }

    /* Ожидание завершения */
    for (i = 0; i < ctx->num_threads; i++) {
        kthread_stop(ctx->threads[i]);
        ctx->threads[i] = NULL;
    }

    /* Агрегация статистики */
    for (i = 0; i < ctx->num_threads; i++) {
        ctx->total_wait_time  = ktime_add(ctx->total_wait_time, ctx->args[i].wait_time);
        ctx->contention_count += ctx->args[i].contentions;
    }

free_arrays:
    kfree(ctx->threads);
    kfree(ctx->args);
    ctx->threads = NULL;
    ctx->args    = NULL;

out:
    ctx->last_run_result = ret;
    atomic_set(&ctx->running, 0);
    return ret;
}

void sd_reset(struct sync_ctx *ctx)
{
    ctx->shared_counter   = 0;
    ctx->total_wait_time  = 0;
    ctx->contention_count = 0;
    ctx->last_run_result  = 0;
}

static int __init sync_demo_init(void)
{
    pr_info("kernel_sync_demo: loaded (threads=%u iterations=%u lock=%s)\n",
            g_ctx->num_threads, g_ctx->iterations,
            sd_lock_name(g_ctx->lock_type));
    return 0;
}

static void __exit sync_demo_exit(void)
{
    /* Подождать, если тест ещё идёт (например, параллельный rmmod) */
    while (atomic_read(&g_ctx->running))
        msleep(10);

    kfree(g_ctx->threads);
    kfree(g_ctx->args);
    g_ctx->threads = NULL;
    g_ctx->args    = NULL;
    pr_info("kernel_sync_demo: unloaded\n");
}

module_init(sync_demo_init);
module_exit(sync_demo_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("c0un7z3r0");
MODULE_DESCRIPTION("Spinlock/Mutex/Semaphore synchronization demo");
