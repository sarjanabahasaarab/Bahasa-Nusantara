#include "09-file-data-io.h"
#include <string.h>

static int add_overflows_u64(uint64_t a, uint64_t b) {
    return b > UINT64_MAX - a;
}

static int memory_ranges_overlap(const void *a, size_t a_bytes,
                                 const void *b, size_t b_bytes) {
    uintptr_t aa = (uintptr_t)a, bb = (uintptr_t)b;
    if (a_bytes > UINTPTR_MAX - aa || b_bytes > UINTPTR_MAX - bb) return 1;
    return aa < bb + b_bytes && bb < aa + a_bytes;
}

static nus_fs_data_result validate_extents(
    const nus_block_device *device, const nus_fs_data_extent *extents,
    size_t count, uint64_t needed_blocks) {
    uint64_t next_logical = 0u;
    size_t i, j;
    if (device == 0 || extents == 0 || count == 0u ||
        device->block_size == 0u || device->total_blocks == 0u)
        return NUS_FS_DATA_INVALID;
    for (i = 0u; i < count; ++i) {
        const nus_fs_data_extent *e = &extents[i];
        if (e->block_count == 0u || e->logical_block != next_logical ||
            add_overflows_u64(e->logical_block, e->block_count) ||
            add_overflows_u64(e->physical_lba, e->block_count))
            return NUS_FS_DATA_EXTENT_CORRUPT;
        if (e->physical_lba >= device->total_blocks ||
            e->block_count > device->total_blocks - e->physical_lba)
            return NUS_FS_DATA_RANGE;
        next_logical += e->block_count;
        for (j = 0u; j < i; ++j) {
            uint64_t a0 = e->physical_lba;
            uint64_t a1 = a0 + e->block_count;
            uint64_t b0 = extents[j].physical_lba;
            uint64_t b1 = b0 + extents[j].block_count;
            if (a0 < b1 && b0 < a1)
                return NUS_FS_DATA_EXTENT_CORRUPT;
        }
    }
    return next_logical < needed_blocks
        ? NUS_FS_DATA_EXTENT_CORRUPT : NUS_FS_DATA_OK;
}

nus_fs_data_result nus_fs_file_read_extents(
    const nus_block_device *device,
    const nus_fs_data_extent *extents, size_t extent_count,
    uint64_t file_size,
    void *output, size_t output_capacity,
    uint8_t *scratch, size_t scratch_capacity) {
    uint64_t needed_blocks, logical = 0u, remaining = file_size;
    size_t i;
    uint8_t *dst = (uint8_t *)output;
    nus_fs_data_result valid;
    if (device == 0 || output == 0 || scratch == 0 ||
        device->block_size == 0u)
        return NUS_FS_DATA_INVALID;
    if (file_size > (uint64_t)output_capacity)
        return NUS_FS_DATA_BUFFER_SMALL;
    if (scratch_capacity < device->block_size)
        return NUS_FS_DATA_BUFFER_SMALL;
    if (file_size == 0u) return NUS_FS_DATA_OK;
    needed_blocks = file_size / device->block_size;
    if (file_size % device->block_size != 0u) ++needed_blocks;
    valid = validate_extents(device, extents, extent_count, needed_blocks);
    if (valid != NUS_FS_DATA_OK) return valid;
    for (i = 0u; i < extent_count && remaining != 0u; ++i) {
        uint64_t b;
        for (b = 0u; b < extents[i].block_count && remaining != 0u; ++b) {
            size_t copy_bytes = remaining < device->block_size
                ? (size_t)remaining : (size_t)device->block_size;
            if (nus_block_device_read(device,
                    extents[i].physical_lba + b, 1u,
                    scratch, scratch_capacity) != NUS_BLOCK_IO_OK)
                return NUS_FS_DATA_DEVICE;
            memcpy(dst, scratch, copy_bytes);
            dst += copy_bytes;
            remaining -= copy_bytes;
            ++logical;
        }
    }
    (void)logical;
    return remaining == 0u ? NUS_FS_DATA_OK : NUS_FS_DATA_EXTENT_CORRUPT;
}


nus_fs_data_result nus_fs_file_write_extents(
    const nus_block_device *device, uint64_t first_data_lba,
    const nus_fs_data_extent *extents, size_t extent_count,
    const void *input, size_t input_length,
    uint8_t *scratch, size_t scratch_capacity,
    uint64_t *blocks_written) {
    const uint8_t *source = (const uint8_t *)input;
    uint64_t needed_blocks, next_logical = 0u, remaining;
    size_t source_offset = 0u;
    if (device == 0 || blocks_written == 0 || scratch == 0 ||
        device->block_size == 0u || device->total_blocks == 0u ||
        device->write_blocks == 0 || (input_length != 0u && input == 0))
        return NUS_FS_DATA_INVALID;
    if (extent_count > SIZE_MAX / sizeof(*extents))
        return NUS_FS_DATA_INVALID;
    if (memory_ranges_overlap(scratch, device->block_size,
            blocks_written, sizeof(*blocks_written)) ||
        memory_ranges_overlap(scratch, device->block_size,
            device, sizeof(*device)) ||
        memory_ranges_overlap(blocks_written, sizeof(*blocks_written),
            device, sizeof(*device)))
        return NUS_FS_DATA_INVALID;
    if (input_length != 0u &&
        (memory_ranges_overlap(scratch, device->block_size, input, input_length) ||
         memory_ranges_overlap(blocks_written, sizeof(*blocks_written), input, input_length)))
        return NUS_FS_DATA_INVALID;
    if (extent_count != 0u &&
        (memory_ranges_overlap(scratch, device->block_size, extents,
             extent_count * sizeof(*extents)) ||
         memory_ranges_overlap(blocks_written, sizeof(*blocks_written), extents,
             extent_count * sizeof(*extents))))
        return NUS_FS_DATA_INVALID;
    *blocks_written = 0u;
    if ((uint64_t)input_length == 0u) {
        return extent_count == 0u ? NUS_FS_DATA_OK : NUS_FS_DATA_EXTENT_CORRUPT;
    }
    if (scratch_capacity < device->block_size)
        return NUS_FS_DATA_BUFFER_SMALL;
    needed_blocks = (uint64_t)input_length / device->block_size;
    if ((uint64_t)input_length % device->block_size != 0u) ++needed_blocks;
    if (extents == 0 || extent_count == 0u)
        return NUS_FS_DATA_EXTENT_CORRUPT;

    /* Validate the complete map before the first device write. */
    for (size_t i = 0u; i < extent_count; ++i) {
        const nus_fs_data_extent *e = &extents[i];
        if (e->block_count == 0u || e->logical_block != next_logical ||
            add_overflows_u64(e->logical_block, e->block_count) ||
            add_overflows_u64(e->physical_lba, e->block_count))
            return NUS_FS_DATA_EXTENT_CORRUPT;
        if (e->physical_lba < first_data_lba ||
            e->physical_lba >= device->total_blocks ||
            e->block_count > device->total_blocks - e->physical_lba)
            return NUS_FS_DATA_RANGE;
        if (e->block_count > UINT64_MAX - next_logical)
            return NUS_FS_DATA_EXTENT_CORRUPT;
        next_logical += e->block_count;
        for (size_t j = 0u; j < i; ++j) {
            uint64_t a0=e->physical_lba, a1=a0+e->block_count;
            uint64_t b0=extents[j].physical_lba, b1=b0+extents[j].block_count;
            if (a0 < b1 && b0 < a1) return NUS_FS_DATA_EXTENT_CORRUPT;
        }
    }
    if (next_logical != needed_blocks) return NUS_FS_DATA_EXTENT_CORRUPT;

    remaining = (uint64_t)input_length;
    for (size_t i = 0u; i < extent_count && remaining != 0u; ++i) {
        for (uint64_t block = 0u; block < extents[i].block_count && remaining != 0u; ++block) {
            size_t copy_bytes = remaining < device->block_size
                ? (size_t)remaining : (size_t)device->block_size;
            memset(scratch, 0, device->block_size);
            memcpy(scratch, source + source_offset, copy_bytes);
            if (nus_block_device_write(device, extents[i].physical_lba + block,
                    1u, scratch, device->block_size) != NUS_BLOCK_IO_OK)
                return NUS_FS_DATA_DEVICE;
            source_offset += copy_bytes;
            remaining -= copy_bytes;
            ++*blocks_written;
        }
    }
    return remaining == 0u ? NUS_FS_DATA_OK : NUS_FS_DATA_EXTENT_CORRUPT;
}
