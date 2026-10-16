#include <linux/kernel.h>
#include <linux/hashtable.h>
#include <linux/slab.h>
#include <linux/random.h>

#include "main.h"

static unsigned int bs_num_buckets(const struct bucket_search_ctx *ctx)
{
	return 1U << ctx->num_buckets_bits;
}

static int bs_add_value(struct bucket_search_ctx *ctx,
			unsigned int value)
{
	struct hash_entry *entry;
	unsigned int bucket;

	entry = kmalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;

	entry->value = value;

	bucket = hash_min(value, ctx->num_buckets_bits);

	hash_add(ctx->htable, &entry->node, bucket);

	return 0;
}

void bs_free_table(struct bucket_search_ctx *ctx)
{
	struct hash_entry *entry;
	struct hlist_node *tmp;
	int bkt;

	hash_for_each_safe(ctx->htable, bkt, tmp, entry, node) {
		hash_del(&entry->node);
		kfree(entry);
	}
}

int bs_rebuild(struct bucket_search_ctx *ctx)
{
	unsigned int i;
	unsigned int value;
	int ret;

	if (!ctx || ctx->array_size == 0)
		return -EINVAL;

	bs_free_table(ctx);

	hash_init(ctx->htable);

	ctx->last_found = 0;
	ctx->last_value = 0;
	ctx->last_bucket = 0;

	for (i = 0; i < ctx->array_size; ++i) {
		value = get_random_u32() % ctx->array_size;

		ret = bs_add_value(ctx, value);
		if (ret) {
			bs_free_table(ctx);
			hash_init(ctx->htable);
			return ret;
		}
	}

	return 0;
}
