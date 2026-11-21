#ifndef KERNEL_PC_DEMO_H
#define KERNEL_PC_DEMO_H

#include <linux/atomic.h>
#include <linux/hrtimer.h>
#include <linux/kfifo.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/interrupt.h>
#include <linux/wait.h>
#include <linux/workqueue.h>

struct pc_ctx {
    unsigned int fifo_size, num_events, interval_us, consumer_type;
    DECLARE_KFIFO_PTR(fifo, unsigned int);
    struct hrtimer timer;
    atomic_t produced, dropped, consumed;
    struct tasklet_struct tasklet;
    struct workqueue_struct *wq;
    struct work_struct work;
    u64 sum;
    unsigned int last_value;
    struct mutex stats_lock;
    spinlock_t stats_spinlock;
    wait_queue_head_t producer_wait;
    struct mutex control_lock;
    bool running;
    bool stopping;
    bool ready;
    int last_run_result;
    unsigned int last_consumer_type;
};

extern struct pc_ctx pc;
extern unsigned int fifo_size, num_events, interval_us, consumer_type;

void pc_tasklet_consumer(unsigned long data);
void pc_work_consumer(struct work_struct *work);
enum hrtimer_restart pc_timer_callback(struct hrtimer *timer);
int pc_run_test(void);
int pc_reset_test(void);
void pc_clear_stats(void);
void pc_stop_consumer(void);

#endif
