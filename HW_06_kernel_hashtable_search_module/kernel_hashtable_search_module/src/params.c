#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/mutex.h>
#include <linux/kstrtox.h>

#include "main.h"

static int search_set(const char *val,
		      const struct kernel_param *kp)
{
	unsigned int value;
	int ret;

	if (!g_ctx)
		return -ENODEV;

	ret = kstrtouint(val, 0, &value);
	if (ret)
		return -EINVAL;

	mutex_lock(&g_ctx->lock);

	ret = bs_search(g_ctx, value);

	if (ret == 0) {
		pr_info("kernel_hashtable_search: value %u found in bucket %u\n",
			value, g_ctx->last_bucket);
	} else if (ret == -ENOENT) {
		pr_info("kernel_hashtable_search: value %u not found\n",
			value);
	}

	mutex_unlock(&g_ctx->lock);

	return ret;
}

static const struct kernel_param_ops search_ops = {
	.set = search_set,
};

module_param_cb(search, &search_ops, NULL, 0200);
MODULE_PARM_DESC(search, "Search for an unsigned integer");

static int result_get(char *buffer,
		      const struct kernel_param *kp)
{
	int ret;

	if (!g_ctx)
		return -ENODEV;

	mutex_lock(&g_ctx->lock);

	ret = scnprintf(buffer,
			PAGE_SIZE,
			"found=%d value=%u bucket=%u\n",
			g_ctx->last_found,
			g_ctx->last_value,
			g_ctx->last_bucket);

	mutex_unlock(&g_ctx->lock);

	return ret;
}

static const struct kernel_param_ops result_ops = {
	.get = result_get,
};

module_param_cb(result, &result_ops, NULL, 0444);
MODULE_PARM_DESC(result, "Last search result");

static int rebuild_set(const char *val,
		       const struct kernel_param *kp)
{
	unsigned int value;
	int ret;

	if (!g_ctx)
		return -ENODEV;

	ret = kstrtouint(val, 0, &value);
	if (ret)
		return -EINVAL;

	if (value == 0)
		return 0;

	mutex_lock(&g_ctx->lock);

	ret = bs_rebuild(g_ctx);

	mutex_unlock(&g_ctx->lock);

	if (ret)
		return ret;

	pr_info("kernel_hashtable_search: table rebuilt\n");

	return 0;
}

static const struct kernel_param_ops rebuild_ops = {
	.set = rebuild_set,
};

module_param_cb(rebuild, &rebuild_ops, NULL, 0200);
MODULE_PARM_DESC(rebuild,
		 "Rebuild hash table when set to a non-zero value");

static int bucket_id_set(const char *val,
			 const struct kernel_param *kp)
{
	unsigned int bucket;
	unsigned int num_buckets;
	int ret;

	if (!g_ctx)
		return -ENODEV;

	ret = kstrtouint(val, 0, &bucket);
	if (ret)
		return -EINVAL;

	num_buckets = 1U << g_ctx->num_buckets_bits;

	if (bucket >= num_buckets)
		return -EINVAL;

	mutex_lock(&g_ctx->lock);
	g_ctx->current_bucket_id = bucket;
	mutex_unlock(&g_ctx->lock);

	return 0;
}

static const struct kernel_param_ops bucket_id_ops = {
	.set = bucket_id_set,
};

module_param_cb(bucket_id, &bucket_id_ops, NULL, 0200);
MODULE_PARM_DESC(bucket_id,
		 "Bucket index used by bucket_dump");

static int bucket_dump_get(char *buffer,
			   const struct kernel_param *kp)
{
	int ret;

	if (!g_ctx)
		return -ENODEV;

	mutex_lock(&g_ctx->lock);

	ret = bs_bucket_dump(g_ctx, buffer, PAGE_SIZE);

	mutex_unlock(&g_ctx->lock);

	return ret;
}

static const struct kernel_param_ops bucket_dump_ops = {
	.get = bucket_dump_get,
};

module_param_cb(bucket_dump, &bucket_dump_ops, NULL, 0444);
MODULE_PARM_DESC(bucket_dump,
		 "Sorted contents of selected bucket");

int bs_params_init(struct bucket_search_ctx *ctx)
{
	return 0;
}

void bs_params_exit(void)
{
}
