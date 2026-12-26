#ifndef NUSANTARA_COMPONENT_09_PARTITION_BLOCK_DEVICE_H
#define NUSANTARA_COMPONENT_09_PARTITION_BLOCK_DEVICE_H
#include "09-block-device-io.h"

/* Optional parent flush callback; required when the slice backs a durable FS. */
typedef int (*nus_partition_flush_fn)(void *context);
typedef struct {
    const nus_block_device *parent;
    uint64_t start_lba;
    uint64_t block_count;
    void *flush_context;
    nus_partition_flush_fn flush;
} nus_partition_block_device_context;

/*
 * Create a partition-relative block device view. The caller owns and must keep
 * both context and slice alive for every operation. Requests are bounded to
 * [start_lba, start_lba + block_count) on the parent device.
 */
nus_block_io_result nus_partition_block_device_init(
    nus_partition_block_device_context *context,
    const nus_block_device *parent,
    uint64_t start_lba, uint64_t block_count,
    void *flush_context, nus_partition_flush_fn flush,
    nus_block_device *slice);

/* Suitable as nus_fs_journal_durable_device.flush with context as argument. */
int nus_partition_block_device_flush(void *context);
#endif
