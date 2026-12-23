#include "09-inode-extent-map-io.h"
#include <string.h>

static uint32_t get_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t get_le64(const uint8_t *p) {
    uint64_t v = 0u;
    for (unsigned i = 0u; i < 8u; ++i) v |= (uint64_t)p[i] << (i * 8u);
    return v;
}
static nus_fs_inode_extent_io_result map_result(nus_fs_extent_io_result r) {
    switch (r) {
    case NUS_FS_EXTENT_IO_OK: return NUS_FS_INODE_EXTENT_IO_OK;
    case NUS_FS_EXTENT_IO_RANGE: return NUS_FS_INODE_EXTENT_IO_RANGE;
    case NUS_FS_EXTENT_IO_BUFFER_SMALL: return NUS_FS_INODE_EXTENT_IO_BUFFER_SMALL;
    case NUS_FS_EXTENT_IO_DEVICE: return NUS_FS_INODE_EXTENT_IO_DEVICE;
    case NUS_FS_EXTENT_IO_CORRUPT: return NUS_FS_INODE_EXTENT_IO_CORRUPT;
    default: return NUS_FS_INODE_EXTENT_IO_INVALID;
    }
}

nus_fs_inode_extent_io_result nus_fs_inode_extent_map_load(
    const nus_block_device *device, const nus_fs_inode_v2 *inode,
    uint8_t *buffer, size_t buffer_capacity,
    nus_fs_data_extent *extents, size_t extent_capacity,
    size_t *extent_count, uint64_t *blocks_read) {
    uint64_t bytes64, records, expected_blocks, actual_blocks = 0u;
    size_t count = 0u;
    nus_fs_extent_io_result result;
    if (device == 0 || inode == 0 || buffer == 0 || extents == 0 ||
        extent_count == 0 || blocks_read == 0 || device->block_size == 0u ||
        device->read_blocks == 0)
        return NUS_FS_INODE_EXTENT_IO_INVALID;
    if (inode->extent_map_blocks == 0u) {
        if (inode->extent_map_lba != 0u || inode->metadata.size_bytes != 0u)
            return NUS_FS_INODE_EXTENT_IO_CORRUPT;
        *extent_count = 0u;
        *blocks_read = 0u;
        return NUS_FS_INODE_EXTENT_IO_OK;
    }
    if (inode->extent_map_lba >= device->total_blocks ||
        inode->extent_map_blocks > device->total_blocks - inode->extent_map_lba)
        return NUS_FS_INODE_EXTENT_IO_RANGE;
    if (device->block_size < NUS_FS_EXTENT_MAP_HEADER_BYTES ||
        inode->extent_map_blocks > (uint64_t)(SIZE_MAX / device->block_size))
        return NUS_FS_INODE_EXTENT_IO_BUFFER_SMALL;
    bytes64 = inode->extent_map_blocks * (uint64_t)device->block_size;
    if (bytes64 > buffer_capacity || bytes64 > SIZE_MAX)
        return NUS_FS_INODE_EXTENT_IO_BUFFER_SMALL;
    if (nus_block_device_read(device, inode->extent_map_lba, 1u, buffer,
                              buffer_capacity) != NUS_BLOCK_IO_OK)
        return NUS_FS_INODE_EXTENT_IO_DEVICE;
    if (memcmp(buffer, "NUSEXT01", 8u) != 0 ||
        get_le32(buffer + 8u) != NUS_FS_EXTENT_MAP_VERSION ||
        get_le32(buffer + 12u) != NUS_FS_EXTENT_MAP_RECORD_BYTES)
        return NUS_FS_INODE_EXTENT_IO_CORRUPT;
    records = get_le64(buffer + 16u);
    if (records == 0u ||
        records > (UINT64_MAX - NUS_FS_EXTENT_MAP_HEADER_BYTES) /
                  NUS_FS_EXTENT_MAP_RECORD_BYTES)
        return NUS_FS_INODE_EXTENT_IO_CORRUPT;
    {
        uint64_t encoded = NUS_FS_EXTENT_MAP_HEADER_BYTES +
                           records * NUS_FS_EXTENT_MAP_RECORD_BYTES;
        expected_blocks = encoded / device->block_size +
                          ((encoded % device->block_size) != 0u);
    }
    if (expected_blocks != inode->extent_map_blocks)
        return NUS_FS_INODE_EXTENT_IO_CORRUPT;
    result = nus_fs_extent_map_load(device, inode->extent_map_lba, buffer,
        buffer_capacity, extents, extent_capacity, &count, &actual_blocks);
    if (result != NUS_FS_EXTENT_IO_OK) return map_result(result);
    if (actual_blocks != inode->extent_map_blocks)
        return NUS_FS_INODE_EXTENT_IO_CORRUPT;
    for (size_t i = 0u; i < count; ++i) {
        if (extents[i].physical_lba >= device->total_blocks ||
            extents[i].block_count > device->total_blocks - extents[i].physical_lba)
            return NUS_FS_INODE_EXTENT_IO_RANGE;
    }
    *extent_count = count;
    *blocks_read = actual_blocks;
    return NUS_FS_INODE_EXTENT_IO_OK;
}
