#include "09-fs-v3-metadata-transaction.h"
#include <string.h>

static int ranges_overlap(const void *left, size_t left_bytes,
                          const void *right, size_t right_bytes) {
    uintptr_t a = (uintptr_t)left, b = (uintptr_t)right;
    if (left_bytes > UINTPTR_MAX - a || right_bytes > UINTPTR_MAX - b)
        return 1;
    return a < b + right_bytes && b < a + left_bytes;
}
static int bytes_zero(const uint8_t *bytes, size_t length) {
    for (size_t i = 0u; i < length; ++i)
        if (bytes[i] != 0u) return 0;
    return 1;
}
static int bitmap_image_valid(const nus_fs_v3_format_layout *layout,
                              const uint8_t *bitmap, size_t bitmap_bytes,
                              size_t transfer_bytes) {
    for (uint64_t block = 0u; block < layout->data_start; ++block)
        if ((bitmap[(size_t)(block / 8u)] &
             (uint8_t)(1u << (block % 8u))) == 0u) return 0;
    if ((layout->total_blocks % 8u) != 0u) {
        uint8_t mask = (uint8_t)(0xFFu << (layout->total_blocks % 8u));
        if ((bitmap[bitmap_bytes - 1u] & mask) != mask) return 0;
    }
    return bytes_zero(bitmap + bitmap_bytes, transfer_bytes - bitmap_bytes);
}

nus_fs_v3_metadata_tx_result nus_fs_v3_metadata_commit_durable(
    const nus_fs_journal_durable_device *durable,
    const nus_fs_v3_format_layout *layout,
    const uint8_t *bitmap_image, size_t bitmap_image_capacity,
    const uint8_t *inode_table_image, size_t inode_table_image_capacity,
    const uint8_t *directory_image, size_t directory_image_capacity,
    uint8_t *payload_scratch, size_t payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t sequence) {
    const nus_block_device *device;
    nus_fs_journal_target targets[3];
    uint64_t bitmap_bytes64, bitmap_transfer_blocks, bitmap_transfer_bytes64;
    uint64_t inode_bytes64, directory_bytes64, total_blocks, payload_bytes64;
    size_t bitmap_bytes, bitmap_transfer_bytes, inode_bytes, directory_bytes;
    size_t payload_bytes, offset = 0u;

    if (durable == 0 || durable->device == 0 || durable->flush == 0 ||
        layout == 0 || bitmap_image == 0 || inode_table_image == 0 ||
        directory_image == 0 || payload_scratch == 0 ||
        journal_header_scratch == 0 || sequence == 0u)
        return NUS_FS_V3_METADATA_TX_INVALID;
    device = durable->device;
    if (nus_fs_v3_format_layout_validate(layout) != NUS_FS_V3_PLAN_OK ||
        device->block_size != layout->block_size ||
        device->total_blocks != layout->total_blocks ||
        device->read_blocks == 0 || device->write_blocks == 0)
        return NUS_FS_V3_METADATA_TX_LAYOUT;

    bitmap_bytes64 = layout->bitmap_bytes;
    bitmap_transfer_blocks = layout->bitmap_blocks;
    if (bitmap_transfer_blocks > UINT64_MAX / layout->block_size ||
        layout->inode_table_blocks > UINT64_MAX / layout->block_size ||
        layout->directory_blocks > UINT64_MAX / layout->block_size)
        return NUS_FS_V3_METADATA_TX_LAYOUT;
    bitmap_transfer_bytes64 = bitmap_transfer_blocks * layout->block_size;
    inode_bytes64 = layout->inode_table_blocks * (uint64_t)layout->block_size;
    directory_bytes64 = layout->directory_blocks * (uint64_t)layout->block_size;
    if (bitmap_bytes64 > SIZE_MAX || bitmap_transfer_bytes64 > SIZE_MAX ||
        inode_bytes64 > SIZE_MAX || directory_bytes64 > SIZE_MAX)
        return NUS_FS_V3_METADATA_TX_CAPACITY;
    bitmap_bytes = (size_t)bitmap_bytes64;
    bitmap_transfer_bytes = (size_t)bitmap_transfer_bytes64;
    inode_bytes = (size_t)inode_bytes64;
    directory_bytes = (size_t)directory_bytes64;
    if (bitmap_image_capacity < bitmap_transfer_bytes ||
        inode_table_image_capacity < inode_bytes ||
        directory_image_capacity < directory_bytes ||
        journal_header_capacity < device->block_size)
        return NUS_FS_V3_METADATA_TX_CAPACITY;
    if (!bitmap_image_valid(layout, bitmap_image, bitmap_bytes,
                            bitmap_transfer_bytes))
        return NUS_FS_V3_METADATA_TX_BITMAP;

    total_blocks = layout->bitmap_blocks + layout->inode_table_blocks;
    if (layout->directory_blocks > UINT64_MAX - total_blocks)
        return NUS_FS_V3_METADATA_TX_LAYOUT;
    total_blocks += layout->directory_blocks;
    if (total_blocks >= layout->journal_blocks ||
        total_blocks > UINT64_MAX / layout->block_size)
        return NUS_FS_V3_METADATA_TX_CAPACITY;
    payload_bytes64 = total_blocks * (uint64_t)layout->block_size;
    if (payload_bytes64 > SIZE_MAX || payload_bytes64 > payload_capacity)
        return NUS_FS_V3_METADATA_TX_CAPACITY;
    payload_bytes = (size_t)payload_bytes64;

    if (ranges_overlap(bitmap_image, bitmap_transfer_bytes,
                       inode_table_image, inode_bytes) ||
        ranges_overlap(bitmap_image, bitmap_transfer_bytes,
                       directory_image, directory_bytes) ||
        ranges_overlap(inode_table_image, inode_bytes,
                       directory_image, directory_bytes) ||
        ranges_overlap(payload_scratch, payload_capacity,
                       bitmap_image, bitmap_transfer_bytes) ||
        ranges_overlap(payload_scratch, payload_capacity,
                       inode_table_image, inode_bytes) ||
        ranges_overlap(payload_scratch, payload_capacity,
                       directory_image, directory_bytes) ||
        ranges_overlap(journal_header_scratch, journal_header_capacity,
                       bitmap_image, bitmap_transfer_bytes) ||
        ranges_overlap(journal_header_scratch, journal_header_capacity,
                       inode_table_image, inode_bytes) ||
        ranges_overlap(journal_header_scratch, journal_header_capacity,
                       directory_image, directory_bytes) ||
        ranges_overlap(payload_scratch, payload_capacity,
                       journal_header_scratch, journal_header_capacity))
        return NUS_FS_V3_METADATA_TX_ALIAS;

    memcpy(payload_scratch + offset, bitmap_image, bitmap_transfer_bytes);
    targets[0] = (nus_fs_journal_target){
        layout->bitmap_start, layout->bitmap_blocks, 0u};
    offset += bitmap_transfer_bytes;
    memcpy(payload_scratch + offset, inode_table_image, inode_bytes);
    targets[1] = (nus_fs_journal_target){
        layout->inode_table_start, layout->inode_table_blocks,
        layout->bitmap_blocks};
    offset += inode_bytes;
    memcpy(payload_scratch + offset, directory_image, directory_bytes);
    targets[2] = (nus_fs_journal_target){
        layout->directory_start, layout->directory_blocks,
        layout->bitmap_blocks + layout->inode_table_blocks};

    if (offset + directory_bytes != payload_bytes)
        return NUS_FS_V3_METADATA_TX_LAYOUT;
    if (nus_fs_journal_batch_commit_durable(durable,
            layout->journal_start, layout->journal_blocks,
            targets, 3u, payload_scratch, payload_bytes, sequence,
            journal_header_scratch, journal_header_capacity) !=
        NUS_FS_JOURNAL_OK)
        return NUS_FS_V3_METADATA_TX_JOURNAL;
    return NUS_FS_V3_METADATA_TX_OK;
}
