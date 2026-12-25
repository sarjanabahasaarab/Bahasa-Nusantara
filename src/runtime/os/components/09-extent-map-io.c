#include "09-extent-map-io.h"
#include <stdint.h>
#include <string.h>

static uint64_t read_le64(const uint8_t *p) {
    uint64_t value = 0u;
    for (unsigned i = 0u; i < 8u; ++i)
        value |= (uint64_t)p[i] << (i * 8u);
    return value;
}

static nus_fs_extent_io_result transfer_result(nus_block_io_result result) {
    if (result == NUS_BLOCK_IO_OK) return NUS_FS_EXTENT_IO_OK;
    if (result == NUS_BLOCK_IO_RANGE) return NUS_FS_EXTENT_IO_RANGE;
    if (result == NUS_BLOCK_IO_BUFFER_SMALL) return NUS_FS_EXTENT_IO_BUFFER_SMALL;
    if (result == NUS_BLOCK_IO_INVALID) return NUS_FS_EXTENT_IO_INVALID;
    return NUS_FS_EXTENT_IO_DEVICE;
}

static int rounded_transfer(const nus_block_device *device, size_t bytes,
                            uint64_t *blocks, size_t *transfer_bytes) {
    uint64_t size;
    uint64_t count;
    if (device == 0 || device->block_size == 0u || bytes == 0u ||
        blocks == 0 || transfer_bytes == 0) return 0;
    size = (uint64_t)device->block_size;
    count = (uint64_t)bytes / size + (((uint64_t)bytes % size) != 0u);
    if (count == 0u || count > (uint64_t)(SIZE_MAX / device->block_size))
        return 0;
    *blocks = count;
    *transfer_bytes = (size_t)count * (size_t)device->block_size;
    return 1;
}

nus_fs_extent_io_result nus_fs_extent_map_store(
    const nus_block_device *device, uint64_t metadata_lba,
    const nus_fs_data_extent *extents, size_t extent_count,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_written) {
    size_t encoded_bytes = 0u, transfer_bytes = 0u;
    uint64_t blocks = 0u;
    nus_fs_extent_map_result encoded;
    nus_block_io_result io;
    if (device == 0 || buffer == 0 || blocks_written == 0 ||
        device->block_size < NUS_FS_EXTENT_MAP_HEADER_BYTES)
        return NUS_FS_EXTENT_IO_INVALID;
    encoded = nus_fs_extent_map_encode(extents, extent_count, buffer,
                                       buffer_capacity, &encoded_bytes);
    if (encoded == NUS_FS_EXTENT_MAP_BUFFER_SMALL)
        return NUS_FS_EXTENT_IO_BUFFER_SMALL;
    if (encoded != NUS_FS_EXTENT_MAP_OK) return NUS_FS_EXTENT_IO_INVALID;
    if (!rounded_transfer(device, encoded_bytes, &blocks, &transfer_bytes))
        return NUS_FS_EXTENT_IO_BUFFER_SMALL;
    if (buffer_capacity < transfer_bytes)
        return NUS_FS_EXTENT_IO_BUFFER_SMALL;
    memset(buffer + encoded_bytes, 0, transfer_bytes - encoded_bytes);
    io = nus_block_device_write(device, metadata_lba, blocks,
                                buffer, transfer_bytes);
    if (io != NUS_BLOCK_IO_OK) return transfer_result(io);
    *blocks_written = blocks;
    return NUS_FS_EXTENT_IO_OK;
}

nus_fs_extent_io_result nus_fs_extent_map_load(
    const nus_block_device *device, uint64_t metadata_lba,
    uint8_t *buffer, size_t buffer_capacity,
    nus_fs_data_extent *extents, size_t extent_capacity,
    size_t *extent_count, uint64_t *blocks_read) {
    uint64_t count64, blocks = 0u;
    size_t transfer_bytes = 0u;
    nus_block_io_result io;
    nus_fs_extent_map_result decoded;
    if (device == 0 || buffer == 0 || extents == 0 ||
        extent_count == 0 || blocks_read == 0 ||
        device->block_size < NUS_FS_EXTENT_MAP_HEADER_BYTES)
        return NUS_FS_EXTENT_IO_INVALID;
    if (buffer_capacity < (size_t)device->block_size)
        return NUS_FS_EXTENT_IO_BUFFER_SMALL;
    io = nus_block_device_read(device, metadata_lba, 1u, buffer,
                               buffer_capacity);
    if (io != NUS_BLOCK_IO_OK) return transfer_result(io);
    if (memcmp(buffer, "NUSEXT01", 8u) != 0 ||
        (uint32_t)buffer[8] != 1u || buffer[9] != 0u ||
        buffer[10] != 0u || buffer[11] != 0u ||
        (uint32_t)buffer[12] != NUS_FS_EXTENT_MAP_RECORD_BYTES ||
        buffer[13] != 0u || buffer[14] != 0u || buffer[15] != 0u)
        return NUS_FS_EXTENT_IO_CORRUPT;
    count64 = read_le64(buffer + 16u);
    if (count64 == 0u ||
        count64 > (uint64_t)((SIZE_MAX - NUS_FS_EXTENT_MAP_HEADER_BYTES) /
                             NUS_FS_EXTENT_MAP_RECORD_BYTES))
        return NUS_FS_EXTENT_IO_CORRUPT;
    {
        size_t encoded_bytes = NUS_FS_EXTENT_MAP_HEADER_BYTES +
            (size_t)count64 * NUS_FS_EXTENT_MAP_RECORD_BYTES;
        if (!rounded_transfer(device, encoded_bytes, &blocks, &transfer_bytes))
            return NUS_FS_EXTENT_IO_BUFFER_SMALL;
    }
    if (buffer_capacity < transfer_bytes)
        return NUS_FS_EXTENT_IO_BUFFER_SMALL;
    io = nus_block_device_read(device, metadata_lba, blocks, buffer,
                               transfer_bytes);
    if (io != NUS_BLOCK_IO_OK) return transfer_result(io);
    decoded = nus_fs_extent_map_decode(buffer, transfer_bytes, extents,
                                       extent_capacity, extent_count);
    if (decoded == NUS_FS_EXTENT_MAP_CAPACITY)
        return NUS_FS_EXTENT_IO_BUFFER_SMALL;
    if (decoded != NUS_FS_EXTENT_MAP_OK) return NUS_FS_EXTENT_IO_CORRUPT;
    *blocks_read = blocks;
    return NUS_FS_EXTENT_IO_OK;
}
