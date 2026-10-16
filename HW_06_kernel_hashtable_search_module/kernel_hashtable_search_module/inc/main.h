#ifndef KERNEL_HASHTABLE_SEARCH_H
#define KERNEL_HASHTABLE_SEARCH_H

#include <linux/hashtable.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/sort.h>
#include <linux/bsearch.h>
#include <linux/random.h>
#include <linux/kernel.h>
#include <linux/uaccess.h>
#include <linux/string.h>

#define BS_OK 0
#define BS_INVALID (-EINVAL)
#define BS_NOMEM (-ENOMEM)
#define BS_NOT_FOUND (-ENOENT)

#define MAX_BUCKET_BITS 16
#define MAX_BUCKETS (1U << MAX_BUCKET_BITS)

struct hash_entry {
    struct hlist_node node;
    unsigned int value;
};

struct bucket_search_ctx {
    unsigned int array_size;
    unsigned int num_buckets_bits;
    DECLARE_HASHTABLE(htable, MAX_BUCKET_BITS);

    int last_found;
    unsigned int last_value;
    unsigned int last_bucket;

    unsigned int current_bucket_id;
    struct mutex lock;
};

extern struct bucket_search_ctx *g_ctx;

int bs_build(struct bucket_search_ctx *ctx);
void bs_clear(struct bucket_search_ctx *ctx);
int bs_search(struct bucket_search_ctx *ctx, unsigned int value);
int bs_bucket_dump(struct bucket_search_ctx *ctx, char *buf, size_t size);

int bs_rebuild(struct bucket_search_ctx *ctx);
void bs_free_table(struct bucket_search_ctx *ctx);

int bs_search(struct bucket_search_ctx *ctx, unsigned int value);
int bs_bucket_dump(struct bucket_search_ctx *ctx,
		   char *buffer, size_t size);

int bs_params_init(struct bucket_search_ctx *ctx);
void bs_params_exit(void);

#endif
