#include "09-partition-block-device.h"

static int partition_read(void *opaque, uint64_t lba,
                          uint64_t count, void *buffer) {
    nus_partition_block_device_context *ctx =
        (nus_partition_block_device_context *)opaque;
    if (!ctx || !ctx->parent || !buffer || count == 0u ||
        lba >= ctx->block_count || count > ctx->block_count - lba ||
        lba > UINT64_MAX - ctx->start_lba)
        return -1;
    return ctx->parent->read_blocks(ctx->parent->context,
        ctx->start_lba + lba, count, buffer);
}

static int partition_write(void *opaque, uint64_t lba,
                           uint64_t count, const void *buffer) {
    nus_partition_block_device_context *ctx =
        (nus_partition_block_device_context *)opaque;
    if (!ctx || !ctx->parent || !buffer || count == 0u ||
        !ctx->parent->write_blocks ||
        lba >= ctx->block_count || count > ctx->block_count - lba ||
        lba > UINT64_MAX - ctx->start_lba)
        return -1;
    return ctx->parent->write_blocks(ctx->parent->context,
        ctx->start_lba + lba, count, buffer);
}

nus_block_io_result nus_partition_block_device_init(
    nus_partition_block_device_context *ctx,
    const nus_block_device *parent,
    uint64_t start_lba, uint64_t block_count,
    void *flush_context, nus_partition_flush_fn flush,
    nus_block_device *slice) {
    if (!ctx || !parent || !slice || !parent->read_blocks ||
        !parent->block_size || !parent->total_blocks || !block_count ||
        start_lba >= parent->total_blocks ||
        block_count > parent->total_blocks - start_lba)
        return NUS_BLOCK_IO_INVALID;
    *ctx = (nus_partition_block_device_context){
        parent, start_lba, block_count, flush_context, flush
    };
    *slice = (nus_block_device){
        ctx, block_count, parent->block_size, partition_read, partition_write
    };
    return NUS_BLOCK_IO_OK;
}

int nus_partition_block_device_flush(void *opaque) {
    nus_partition_block_device_context *ctx =
        (nus_partition_block_device_context *)opaque;
    if (!ctx || !ctx->flush) return -1;
    return ctx->flush(ctx->flush_context);
}
