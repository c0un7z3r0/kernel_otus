#include "sync_demo.h"

void sd_lock(struct sync_ctx *ctx, unsigned int lock_type)
{
    switch (lock_type) {
    case 0:
        spin_lock(&ctx->slock);
        break;
    case 1:
        mutex_lock(&ctx->mlock);
        break;
    case 2:
        down(&ctx->sem);
        break;
    default:
        break;
    }
}

void sd_unlock(struct sync_ctx *ctx, unsigned int lock_type)
{
    switch (lock_type) {
    case 0:
        spin_unlock(&ctx->slock);
        break;
    case 1:
        mutex_unlock(&ctx->mlock);
        break;
    case 2:
        up(&ctx->sem);
        break;
    default:
        break;
    }
}

const char *sd_lock_name(unsigned int lock_type)
{
    switch (lock_type) {
    case 0:  return "spinlock";
    case 1:  return "mutex";
    case 2:  return "semaphore";
    default: return "unknown";
    }
}
