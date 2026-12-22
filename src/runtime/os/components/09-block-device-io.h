#ifndef NUSANTARA_COMPONENT_09_BLOCK_DEVICE_IO_H
#define NUSANTARA_COMPONENT_09_BLOCK_DEVICE_IO_H

#include <stddef.h>
#include <stdint.h>

typedef int (*nus_block_read_fn)(void *context, uint64_t lba,
                                uint64_t block_count, void *buffer);
typedef int (*nus_block_write_fn)(void *context, uint64_t lba,
                                  uint64_t block_count, const void *buffer);

typedef struct {
    void *context;
    uint64_t total_blocks;
    uint32_t block_size;
    nus_block_read_fn read_blocks;
    nus_block_write_fn write_blocks;
} nus_block_device;

typedef enum {
    NUS_BLOCK_IO_OK = 0,
    NUS_BLOCK_IO_INVALID = 1,
    NUS_BLOCK_IO_RANGE = 2,
    NUS_BLOCK_IO_BUFFER_SMALL = 3,
    NUS_BLOCK_IO_FAILED = 4
} nus_block_io_result;

/* Validates requests before dispatching to a device-specific callback. */
nus_block_io_result nus_block_device_read(
    const nus_block_device *device, uint64_t lba, uint64_t block_count,
    void *buffer, size_t buffer_bytes);
nus_block_io_result nus_block_device_write(
    const nus_block_device *device, uint64_t lba, uint64_t block_count,
    const void *buffer, size_t buffer_bytes);

#endif
