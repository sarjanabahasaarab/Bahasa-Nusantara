#include "08-block-range.h"

nus_block_status nus_block_request_validate(nus_block_request r,
                                             uint64_t capacity) {
    if (r.blocks == 0u) return NUS_BLOCK_INVALID;
    if (r.lba > capacity || (uint64_t)r.blocks > capacity - r.lba)
        return NUS_BLOCK_OUT_OF_RANGE;
    return NUS_BLOCK_OK;
}

nus_block_status nus_block_request_buffer_validate(nus_block_request r,
                                                     uint32_t block_size,
                                                     size_t buffer_size) {
    uint64_t required;
    if (r.blocks == 0u || block_size == 0u) return NUS_BLOCK_INVALID;
    if ((uint64_t)r.blocks > UINT64_MAX / (uint64_t)block_size)
        return NUS_BLOCK_OUT_OF_RANGE;
    required = (uint64_t)r.blocks * (uint64_t)block_size;
    if (required > (uint64_t)SIZE_MAX || required > (uint64_t)buffer_size)
        return NUS_BLOCK_BUFFER_TOO_SMALL;
    return NUS_BLOCK_OK;
}

nus_block_status nus_block_range_device_validate(const nus_block_range_device *device) {
    if (device == NULL || device->capacity_blocks == 0u ||
        device->block_size_bytes == 0u || device->read_only > 1u ||
        device->read == NULL) return NUS_BLOCK_INVALID;
    if (device->read_only == 0u && device->write == NULL)
        return NUS_BLOCK_INVALID;
    return NUS_BLOCK_OK;
}

nus_block_status nus_block_range_device_read(nus_block_range_device *device,
                                       nus_block_request request,
                                       void *buffer, size_t buffer_bytes) {
    nus_block_status status;
    uint64_t transfer_bytes;
    if (nus_block_range_device_validate(device) != NUS_BLOCK_OK ||
        buffer == NULL) return NUS_BLOCK_INVALID;
    status = nus_block_request_validate(request, device->capacity_blocks);
    if (status != NUS_BLOCK_OK) return status;
    status = nus_block_request_buffer_validate(request, device->block_size_bytes,
                                               buffer_bytes);
    if (status != NUS_BLOCK_OK) return status;
    transfer_bytes = (uint64_t)request.blocks * device->block_size_bytes;
    if (device->read(device->context, request.lba, request.blocks,
                     buffer, (size_t)transfer_bytes) != 0)
        return NUS_BLOCK_IO_ERROR;
    return NUS_BLOCK_OK;
}

nus_block_status nus_block_range_device_write(nus_block_range_device *device,
                                        nus_block_request request,
                                        const void *buffer, size_t buffer_bytes) {
    nus_block_status status;
    uint64_t transfer_bytes;
    if (nus_block_range_device_validate(device) != NUS_BLOCK_OK ||
        buffer == NULL) return NUS_BLOCK_INVALID;
    if (device->read_only != 0u) return NUS_BLOCK_READ_ONLY;
    status = nus_block_request_validate(request, device->capacity_blocks);
    if (status != NUS_BLOCK_OK) return status;
    status = nus_block_request_buffer_validate(request, device->block_size_bytes,
                                               buffer_bytes);
    if (status != NUS_BLOCK_OK) return status;
    transfer_bytes = (uint64_t)request.blocks * device->block_size_bytes;
    if (device->write(device->context, request.lba, request.blocks,
                      buffer, (size_t)transfer_bytes) != 0)
        return NUS_BLOCK_IO_ERROR;
    return NUS_BLOCK_OK;
}

nus_block_status nus_block_range_device_flush(nus_block_range_device *device) {
    if (nus_block_range_device_validate(device) != NUS_BLOCK_OK)
        return NUS_BLOCK_INVALID;
    if (device->flush == NULL) return NUS_BLOCK_UNSUPPORTED;
    return device->flush(device->context) == 0 ? NUS_BLOCK_OK : NUS_BLOCK_IO_ERROR;
}
