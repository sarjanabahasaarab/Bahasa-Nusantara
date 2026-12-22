#include "09-block-device-io.h"
#include <stdint.h>

static nus_block_io_result validate_request(
    const nus_block_device *device, uint64_t lba, uint64_t block_count,
    const void *buffer, size_t buffer_bytes, size_t *required_bytes) {
    uint64_t required;

    if (device == 0 || buffer == 0 || required_bytes == 0 ||
        device->block_size == 0u || device->total_blocks == 0u ||
        block_count == 0u) return NUS_BLOCK_IO_INVALID;

    if (lba >= device->total_blocks ||
        block_count > device->total_blocks - lba)
        return NUS_BLOCK_IO_RANGE;

    if (block_count > (uint64_t)(SIZE_MAX / (size_t)device->block_size))
        return NUS_BLOCK_IO_BUFFER_SMALL;

    required = block_count * (uint64_t)device->block_size;
    if (required > (uint64_t)SIZE_MAX) return NUS_BLOCK_IO_BUFFER_SMALL;
    *required_bytes = (size_t)required;
    if (buffer_bytes < *required_bytes) return NUS_BLOCK_IO_BUFFER_SMALL;
    return NUS_BLOCK_IO_OK;
}

nus_block_io_result nus_block_device_read(
    const nus_block_device *device, uint64_t lba, uint64_t block_count,
    void *buffer, size_t buffer_bytes) {
    size_t required_bytes;
    nus_block_io_result result =
        validate_request(device, lba, block_count, buffer, buffer_bytes,
                         &required_bytes);
    (void)required_bytes;
    if (result != NUS_BLOCK_IO_OK) return result;
    if (device->read_blocks == 0) return NUS_BLOCK_IO_INVALID;
    return device->read_blocks(device->context, lba, block_count, buffer) == 0
        ? NUS_BLOCK_IO_OK : NUS_BLOCK_IO_FAILED;
}

nus_block_io_result nus_block_device_write(
    const nus_block_device *device, uint64_t lba, uint64_t block_count,
    const void *buffer, size_t buffer_bytes) {
    size_t required_bytes;
    nus_block_io_result result =
        validate_request(device, lba, block_count, buffer, buffer_bytes,
                         &required_bytes);
    (void)required_bytes;
    if (result != NUS_BLOCK_IO_OK) return result;
    if (device->write_blocks == 0) return NUS_BLOCK_IO_INVALID;
    return device->write_blocks(device->context, lba, block_count, buffer) == 0
        ? NUS_BLOCK_IO_OK : NUS_BLOCK_IO_FAILED;
}
