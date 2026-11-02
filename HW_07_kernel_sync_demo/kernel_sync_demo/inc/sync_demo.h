#ifndef _SYNC_DEMO_H
#define _SYNC_DEMO_H

#include <linux/types.h>
#include <linux/errno.h>
#include <linux/spinlock.h>
#include <linux/mutex.h>
#include <linux/semaphore.h>
#include <linux/ktime.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/atomic.h>

/* Коды возврата */
#define SD_OK        0
#define SD_INVALID   (-EINVAL)
#define SD_NOMEM     (-ENOMEM)
#define SD_BUSY      (-EBUSY)

/* Ограничения */
#define SD_MIN_THREADS   1
#define SD_MAX_THREADS   32
#define SD_MIN_ITERS     1
#define SD_MAX_ITERS     1000000

/* Порог ожидания для подсчёта contention (нс) */
#define SD_CONTENTION_THRESHOLD_NS 100

struct sync_ctx;

struct worker_args {
    struct sync_ctx *ctx;
    unsigned int     thread_id;
    ktime_t          wait_time;
    unsigned int     contentions;
};

struct sync_ctx {
    unsigned int num_threads;
    unsigned int iterations;
    unsigned int lock_type;

    long long    shared_counter;

    spinlock_t   slock;
    struct mutex mlock;
    struct semaphore sem;

    ktime_t      total_wait_time;
    unsigned int contention_count;

    struct task_struct **threads;
    struct worker_args  *args;
    atomic_t     threads_done;
    atomic_t     running;
    int          last_run_result;
};

extern struct sync_ctx *g_ctx;

/* worker.c */
int  sd_worker_fn(void *data);

/* sync.c */
void        sd_lock(struct sync_ctx *ctx, unsigned int lock_type);
void        sd_unlock(struct sync_ctx *ctx, unsigned int lock_type);
const char *sd_lock_name(unsigned int lock_type);

/* main.c */
int  sd_run_test(struct sync_ctx *ctx);
void sd_reset(struct sync_ctx *ctx);

#endif /* _SYNC_DEMO_H */
