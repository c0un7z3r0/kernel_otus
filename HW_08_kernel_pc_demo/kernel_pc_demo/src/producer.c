#include <linux/kernel.h>
#include <linux/random.h>
#include "pc.h"

enum hrtimer_restart pc_timer_callback(struct hrtimer *timer)
{
    struct pc_ctx *ctx = container_of(timer, struct pc_ctx, timer);
    unsigned int val;
    int total;

    total = atomic_read(&ctx->produced) + atomic_read(&ctx->dropped);
    if (total >= ctx->num_events) {
        wake_up(&ctx->producer_wait);
        return HRTIMER_NORESTART;
    }

    val = get_random_u32() % 1000;
    if (!kfifo_put(&ctx->fifo, val))
        atomic_inc(&ctx->dropped);
    else
        atomic_inc(&ctx->produced);

    if (ctx->consumer_type == 0)
        tasklet_schedule(&ctx->tasklet);
    else
        queue_work(ctx->wq, &ctx->work);

    total = atomic_read(&ctx->produced) + atomic_read(&ctx->dropped);
    if (total >= ctx->num_events) {
        wake_up(&ctx->producer_wait);
        return HRTIMER_NORESTART;
    }
    hrtimer_forward_now(timer, ns_to_ktime((u64)ctx->interval_us * 1000));
    return HRTIMER_RESTART;
}
