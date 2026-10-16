#!/bin/sh

sudo insmod kernel_hashtable_search.ko array_size=1000 num_buckets_bits=6

echo 42 | sudo tee /sys/module/kernel_hashtable_search/parameters/search
cat /sys/module/kernel_hashtable_search/parameters/result

echo 10 | sudo tee /sys/module/kernel_hashtable_search/parameters/bucket_id
cat /sys/module/kernel_hashtable_search/parameters/bucket_dump

echo 1 | sudo tee /sys/module/kernel_hashtable_search/parameters/rebuild

sudo rmmod kernel_hashtable_search
