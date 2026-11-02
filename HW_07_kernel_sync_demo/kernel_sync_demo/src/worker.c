#include <linux/ktime.h>
#include "sync_demo.h"

int sd_worker_fn(void *data)
{
    struct worker_args *wa = data;
    struct sync_ctx    *ctx = wa->ctx;

    const unsigned int lock  = ctx->lock_type;
    const unsigned int iters = ctx->iterations;
    unsigned int i;
    ktime_t t_before, t_after;
    s64 delta;

    for (i = 0; i < iters; i++) {
        /* ---- increment ---- */
        t_before = ktime_get();
        sd_lock(ctx, lock);
        t_after  = ktime_get();
        delta = ktime_to_ns(ktime_sub(t_after, t_before));
        if (delta > SD_CONTENTION_THRESHOLD_NS) {
            wa->wait_time = ktime_add_ns(wa->wait_time, delta);
            wa->contentions++;
        }
        ctx->shared_counter++;
        sd_unlock(ctx, lock);

        /* ---- decrement ---- */
        t_before = ktime_get();
        sd_lock(ctx, lock);
        t_after  = ktime_get();
        delta = ktime_to_ns(ktime_sub(t_after, t_before));
        if (delta > SD_CONTENTION_THRESHOLD_NS) {
            wa->wait_time = ktime_add_ns(wa->wait_time, delta);
            wa->contentions++;
        }
        ctx->shared_counter--;
        sd_unlock(ctx, lock);
    }

    atomic_inc(&ctx->threads_done);
    return 0;
}
