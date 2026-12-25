#ifndef NUSANTARA_COMPONENT_08_BLOCK_RANGE_H
#define NUSANTARA_COMPONENT_08_BLOCK_RANGE_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t lba;
    uint32_t blocks;
} nus_block_request;

typedef enum {
    NUS_BLOCK_OK = 0,
    NUS_BLOCK_INVALID = -1,
    NUS_BLOCK_OUT_OF_RANGE = -2,
    NUS_BLOCK_BUFFER_TOO_SMALL = -3,
    NUS_BLOCK_READ_ONLY = -4,
    NUS_BLOCK_IO_ERROR = -5,
    NUS_BLOCK_UNSUPPORTED = -6
} nus_block_status;

/* Backend callbacks return zero on success and nonzero on I/O failure. */
typedef int (*nus_block_range_read_fn)(void *context, uint64_t lba, uint32_t blocks,
                                 void *buffer, size_t buffer_bytes);
typedef int (*nus_block_range_write_fn)(void *context, uint64_t lba, uint32_t blocks,
                                  const void *buffer, size_t buffer_bytes);
typedef int (*nus_block_range_flush_fn)(void *context);

typedef struct {
    uint64_t capacity_blocks;
    uint32_t block_size_bytes;
    uint8_t read_only;
    void *context;
    nus_block_range_read_fn read;
    nus_block_range_write_fn write;
    nus_block_range_flush_fn flush;
} nus_block_range_device;

nus_block_status nus_block_request_validate(nus_block_request request,
                                             uint64_t capacity_blocks);
nus_block_status nus_block_request_buffer_validate(nus_block_request request,
                                                     uint32_t block_size_bytes,
                                                     size_t buffer_size_bytes);
nus_block_status nus_block_range_device_validate(const nus_block_range_device *device);
nus_block_status nus_block_range_device_read(nus_block_range_device *device,
                                              nus_block_request request,
                                              void *buffer, size_t buffer_bytes);
nus_block_status nus_block_range_device_write(nus_block_range_device *device,
                                               nus_block_request request,
                                               const void *buffer, size_t buffer_bytes);
                                        nus_block_request request,
                                        const void *buffer, size_t buffer_bytes);
nus_block_status nus_block_range_device_flush(nus_block_range_device *device);

#endif
