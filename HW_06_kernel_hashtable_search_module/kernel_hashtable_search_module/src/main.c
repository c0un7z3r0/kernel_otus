#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/hashtable.h>
#include <linux/mutex.h>
#include <linux/slab.h>

#include "main.h"

#define MODULE_NAME "kernel_hashtable_search"

struct bucket_search_ctx *g_ctx;

unsigned int array_size = 1024;
unsigned int num_buckets_bits = 6;

module_param(array_size, uint, 0444);
MODULE_PARM_DESC(array_size,
		 "Number of generated elements and value range");

module_param(num_buckets_bits, uint, 0444);
MODULE_PARM_DESC(num_buckets_bits,
		 "Number of hash bucket bits, 1..16");

static int __init kernel_hashtable_search_init(void)
{
	int ret;

	if (array_size == 0) {
		pr_err(MODULE_NAME ": array_size must be > 0\n");
		return -EINVAL;
	}

	if (num_buckets_bits == 0 || num_buckets_bits > MAX_BUCKET_BITS) {
		pr_err(MODULE_NAME
		       ": num_buckets_bits must be in range 1..16\n");
		return -EINVAL;
	}

	g_ctx = kzalloc(sizeof(*g_ctx), GFP_KERNEL);
	if (!g_ctx)
		return -ENOMEM;

	g_ctx->array_size = array_size;
	g_ctx->num_buckets_bits = num_buckets_bits;
	g_ctx->last_found = 0;
	g_ctx->last_value = 0;
	g_ctx->last_bucket = 0;
	g_ctx->current_bucket_id = 0;

	mutex_init(&g_ctx->lock);

	ret = bs_rebuild(g_ctx);
	if (ret) {
		kfree(g_ctx);
		g_ctx = NULL;
		return ret;
	}

	ret = bs_params_init(g_ctx);
	if (ret) {
		bs_free_table(g_ctx);
		kfree(g_ctx);
		g_ctx = NULL;
		return ret;
	}

	pr_info(MODULE_NAME ": loaded: array_size=%u buckets=%u\n",
		g_ctx->array_size,
		1U << g_ctx->num_buckets_bits);

	return 0;
}

static void __exit kernel_hashtable_search_exit(void)
{
	if (!g_ctx)
		return;

	bs_params_exit();

	mutex_lock(&g_ctx->lock);
	bs_free_table(g_ctx);
	mutex_unlock(&g_ctx->lock);

	kfree(g_ctx);
	g_ctx = NULL;

	pr_info(MODULE_NAME ": unloaded\n");
}

module_init(kernel_hashtable_search_init);
module_exit(kernel_hashtable_search_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("c0un7z3r0");
MODULE_DESCRIPTION("Linux kernel module: Hashtable + sorted buckets + binary search");
MODULE_VERSION("1.0");
