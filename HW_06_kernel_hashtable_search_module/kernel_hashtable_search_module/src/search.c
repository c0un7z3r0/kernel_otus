#include <linux/kernel.h>
#include <linux/hashtable.h>
#include <linux/slab.h>
#include <linux/sort.h>
#include <linux/bsearch.h>
#include <linux/mutex.h>

#include "main.h"

static int hash_entry_ptr_cmp(const void *a, const void *b)
{
	const struct hash_entry * const *ea = a;
	const struct hash_entry * const *eb = b;

	if ((*ea)->value < (*eb)->value)
		return -1;

	if ((*ea)->value > (*eb)->value)
		return 1;

	return 0;
}

static int hash_entry_bsearch_cmp(const void *key, const void *element)
{
	const unsigned int *value = key;
	const struct hash_entry * const *entry = element;

	if (*value < (*entry)->value)
		return -1;

	if (*value > (*entry)->value)
		return 1;

	return 0;
}

static int collect_bucket(struct bucket_search_ctx *ctx,
			  unsigned int bucket,
			  struct hash_entry ***out_entries,
			  size_t *out_count)
{
	struct hash_entry *entry;
	struct hash_entry **entries;
	size_t count = 0;
	size_t i = 0;

	*out_entries = NULL;
	*out_count = 0;

	/*
	 * Первый проход — подсчёт элементов.
	 */
	hash_for_each_possible(ctx->htable, entry, node, bucket) {
		count++;
	}

	if (count == 0)
		return 0;

	entries = kmalloc_array(count, sizeof(*entries), GFP_KERNEL);
	if (!entries)
		return -ENOMEM;

	/*
	 * Второй проход — заполнение массива указателей.
	 */
	hash_for_each_possible(ctx->htable, entry, node, bucket) {
		if (i >= count)
			break;

		entries[i++] = entry;
	}

	*out_entries = entries;
	*out_count = count;

	return 0;
}

int bs_search(struct bucket_search_ctx *ctx, unsigned int value)
{
	struct hash_entry **entries = NULL;
	struct hash_entry **found;
	size_t count = 0;
	unsigned int bucket;
	int ret;

	if (!ctx)
		return -EINVAL;

	if (value >= ctx->array_size) {
		ctx->last_found = 0;
		ctx->last_value = value;
		ctx->last_bucket = hash_min(value,
					    ctx->num_buckets_bits);

		return -ENOENT;
	}

	bucket = hash_min(value, ctx->num_buckets_bits);

	ret = collect_bucket(ctx, bucket, &entries, &count);
	if (ret)
		return ret;

	ctx->last_value = value;
	ctx->last_bucket = bucket;

	if (count == 0) {
		ctx->last_found = 0;
		kfree(entries);
		return -ENOENT;
	}

	/*
	 * Сортировка массива УКАЗАТЕЛЕЙ на hash_entry.
	 */
	sort(entries,
	     count,
	     sizeof(*entries),
	     hash_entry_ptr_cmp,
	     NULL);

	/*
	 * Обязательный бинарный поиск.
	 */
	found = bsearch(&value,
			entries,
			count,
			sizeof(*entries),
			hash_entry_bsearch_cmp);

	ctx->last_found = (found != NULL);

	kfree(entries);

	return found ? 0 : -ENOENT;
}

int bs_bucket_dump(struct bucket_search_ctx *ctx,
		   char *buffer,
		   size_t size)
{
	struct hash_entry **entries = NULL;
	size_t count = 0;
	size_t i;
	size_t pos = 0;
	unsigned int bucket;
	int ret;

	if (!ctx || !buffer || size == 0)
		return -EINVAL;

	bucket = ctx->current_bucket_id;

	if (bucket >= (1U << ctx->num_buckets_bits))
		return -EINVAL;

	ret = collect_bucket(ctx, bucket, &entries, &count);
	if (ret)
		return ret;

	if (count > 0) {
		sort(entries,
		     count,
		     sizeof(*entries),
		     hash_entry_ptr_cmp,
		     NULL);
	}

	pos += scnprintf(buffer + pos,
			 size - pos,
			 "bucket=%u len=%zu:",
			 bucket,
			 count);

	for (i = 0; i < count && pos < size; ++i) {
		pos += scnprintf(buffer + pos,
				 size - pos,
				 " %u",
				 entries[i]->value);
	}

	if (pos < size)
		pos += scnprintf(buffer + pos, size - pos, "\n");

	kfree(entries);

	return pos;
}
