#include "09-fs-v3-file-read.h"
#include "09-fs-format-v3-plan.h"
#include <stdint.h>

static int inode_table_valid(const nus_fs_inode_v2_table *table) {
    uint8_t encoded[NUS_FS_INODE_V2_RECORD_BYTES];
    size_t occupied = 0u;
    if (table == 0 || table->slots == 0 || table->capacity == 0u ||
        table->count > table->capacity) return 0;
    for (size_t i = 0u; i < table->capacity; ++i) {
        const nus_fs_inode_v2_slot *slot = &table->slots[i];
        if (slot->occupied != 0 && slot->occupied != 1) return 0;
        if (!slot->occupied) continue;
        if (nus_fs_inode_v2_encode(&slot->inode, encoded, sizeof encoded) !=
            NUS_FS_INODE_V2_OK) return 0;
        for (size_t j = 0u; j < i; ++j) {
            const nus_fs_inode_v2_slot *prior = &table->slots[j];
            if (prior->occupied &&
                prior->inode.metadata.inode_number ==
                    slot->inode.metadata.inode_number) return 0;
        }
        ++occupied;
    }
    return occupied == table->count;
}

static const nus_fs_inode_v2_slot *find_inode(
    const nus_fs_inode_v2_table *table, uint64_t inode_number) {
    for (size_t i = 0u; i < table->capacity; ++i) {
        const nus_fs_inode_v2_slot *slot = &table->slots[i];
        if (slot->occupied &&
            slot->inode.metadata.inode_number == inode_number)
            return slot;
    }
    return 0;
}

static int allocated_range(const nus_fs_v3_mount *mount,
                           uint64_t start, uint64_t count) {
    if (count == 0u || start < mount->layout.data_start ||
        start >= mount->layout.total_blocks ||
        count > mount->layout.total_blocks - start)
        return 0;
    for (uint64_t block = start; block < start + count; ++block)
        if (!nus_fs_block_is_allocated(&mount->allocator, block)) return 0;
    return 1;
}

nus_fs_v3_file_read_result nus_fs_v3_file_read(
    const nus_block_device *device, const nus_fs_v3_mount *mount,
    const nus_fs_inode_v2_table *inode_table, uint64_t inode_number,
    void *output, size_t output_capacity,
    uint8_t *map_scratch, size_t map_scratch_capacity,
    nus_fs_data_extent *extent_scratch, size_t extent_capacity,
    uint8_t *data_scratch, size_t data_scratch_capacity,
    size_t *bytes_read) {
    const nus_fs_inode_v2_slot *slot;
    uint8_t encoded[NUS_FS_INODE_V2_RECORD_BYTES];
    size_t extent_count = 0u;
    uint64_t map_blocks_read = 0u;
    nus_fs_inode_extent_io_result map_result;
    nus_fs_data_result data_result;

    if (device == 0 || mount == 0 || inode_table == 0 ||
        !inode_table_valid(inode_table) || inode_number == 0u ||
        output == 0 || map_scratch == 0 || extent_scratch == 0 ||
        extent_capacity == 0u || data_scratch == 0 || bytes_read == 0 ||
        device->read_blocks == 0)
        return NUS_FS_V3_FILE_READ_INVALID;
    if (mount->mounted != 1) return NUS_FS_V3_FILE_READ_NOT_MOUNTED;
    if (nus_fs_v3_format_layout_validate(&mount->layout) != NUS_FS_V3_PLAN_OK ||
        device->block_size != mount->layout.block_size ||
        device->total_blocks != mount->layout.total_blocks ||
        mount->layout.bitmap_bytes > SIZE_MAX ||
        mount->allocator.bitmap == 0 ||
        mount->allocator.total_blocks != mount->layout.total_blocks ||
        mount->allocator.first_allocatable_block != mount->layout.data_start ||
        mount->allocator.bitmap_bytes < (size_t)mount->layout.bitmap_bytes ||
        map_scratch_capacity < device->block_size ||
        data_scratch_capacity < device->block_size)
        return NUS_FS_V3_FILE_READ_INVALID;

    slot = find_inode(inode_table, inode_number);
    if (slot == 0) return NUS_FS_V3_FILE_READ_NOT_FOUND;
    if (slot->inode.metadata.type != NUS_FS_NODE_REGULAR)
        return NUS_FS_V3_FILE_READ_NOT_REGULAR;
    if (nus_fs_inode_v2_encode(&slot->inode, encoded, sizeof encoded) !=
        NUS_FS_INODE_V2_OK)
        return NUS_FS_V3_FILE_READ_EXTENT_MAP;
    if (slot->inode.metadata.size_bytes > SIZE_MAX ||
        slot->inode.metadata.size_bytes > output_capacity)
        return NUS_FS_V3_FILE_READ_BUFFER_SMALL;

    map_result = nus_fs_inode_extent_map_load(device, &slot->inode,
        map_scratch, map_scratch_capacity, extent_scratch, extent_capacity,
        &extent_count, &map_blocks_read);
    if (map_result == NUS_FS_INODE_EXTENT_IO_BUFFER_SMALL)
        return NUS_FS_V3_FILE_READ_BUFFER_SMALL;
    if (map_result == NUS_FS_INODE_EXTENT_IO_RANGE)
        return NUS_FS_V3_FILE_READ_RANGE;
    if (map_result == NUS_FS_INODE_EXTENT_IO_DEVICE)
        return NUS_FS_V3_FILE_READ_DEVICE;
    if (map_result != NUS_FS_INODE_EXTENT_IO_OK)
        return NUS_FS_V3_FILE_READ_EXTENT_MAP;

    if (slot->inode.extent_map_blocks != 0u) {
        if (map_blocks_read != slot->inode.extent_map_blocks ||
            !allocated_range(mount, slot->inode.extent_map_lba,
                             slot->inode.extent_map_blocks))
            return NUS_FS_V3_FILE_READ_EXTENT_MAP;
    } else if (slot->inode.metadata.size_bytes != 0u) {
        return NUS_FS_V3_FILE_READ_EXTENT_MAP;
    }

    for (size_t i = 0u; i < extent_count; ++i) {
        const nus_fs_data_extent *extent = &extent_scratch[i];
        uint64_t end = extent->physical_lba + extent->block_count;
        if (!allocated_range(mount, extent->physical_lba,
                             extent->block_count))
            return NUS_FS_V3_FILE_READ_RANGE;
        if (slot->inode.extent_map_blocks != 0u &&
            extent->physical_lba < slot->inode.extent_map_lba +
                slot->inode.extent_map_blocks &&
            slot->inode.extent_map_lba < end)
            return NUS_FS_V3_FILE_READ_EXTENT_MAP;
    }

    data_result = nus_fs_file_read_extents(device, extent_scratch,
        extent_count, slot->inode.metadata.size_bytes, output,
        output_capacity, data_scratch, data_scratch_capacity);
    if (data_result == NUS_FS_DATA_BUFFER_SMALL)
        return NUS_FS_V3_FILE_READ_BUFFER_SMALL;
    if (data_result == NUS_FS_DATA_RANGE)
        return NUS_FS_V3_FILE_READ_RANGE;
    if (data_result == NUS_FS_DATA_DEVICE)
        return NUS_FS_V3_FILE_READ_DEVICE;
    if (data_result != NUS_FS_DATA_OK)
        return NUS_FS_V3_FILE_READ_EXTENT_MAP;
    if (slot->inode.metadata.size_bytes > SIZE_MAX)
        return NUS_FS_V3_FILE_READ_BUFFER_SMALL;
    *bytes_read = (size_t)slot->inode.metadata.size_bytes;
    return NUS_FS_V3_FILE_READ_OK;
}
