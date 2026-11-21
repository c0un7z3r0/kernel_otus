#include <linux/delay.h>
#include <linux/kernel.h>
#include "pc.h"

void pc_tasklet_consumer(unsigned long data)
{
    struct pc_ctx *ctx = (struct pc_ctx *)data;
    unsigned int val;
    unsigned long flags;

    while (kfifo_get(&ctx->fifo, &val)) {
        spin_lock_irqsave(&ctx->stats_spinlock, flags);
        ctx->sum += val;
        ctx->last_value = val;
        atomic_inc(&ctx->consumed);
        spin_unlock_irqrestore(&ctx->stats_spinlock, flags);
    }
}

void pc_work_consumer(struct work_struct *work)
{
    struct pc_ctx *ctx = container_of(work, struct pc_ctx, work);
    unsigned int val;
    unsigned long flags;

    for (;;) {
        if (kfifo_get(&ctx->fifo, &val)) {
            mutex_lock(&ctx->stats_lock);
            spin_lock_irqsave(&ctx->stats_spinlock, flags);
            ctx->sum += val;
            ctx->last_value = val;
            atomic_inc(&ctx->consumed);
            spin_unlock_irqrestore(&ctx->stats_spinlock, flags);
            mutex_unlock(&ctx->stats_lock);
        } else {
            if (READ_ONCE(ctx->stopping) ||
                atomic_read(&ctx->produced) + atomic_read(&ctx->dropped) >=
                ctx->num_events)
                break;
            msleep(1);
        }
    }
}
