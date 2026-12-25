#include "09-fs-v3-formatter.h"
#include <string.h>

static int bytes_zero(const uint8_t *p, size_t n) {
    for (size_t i = 0u; i < n; ++i)
        if (p[i] != 0u) return 0;
    return 1;
}
static int ranges_overlap(const void *left, size_t left_bytes,
                          const void *right, size_t right_bytes) {
    uintptr_t a = (uintptr_t)left, b = (uintptr_t)right;
    if (left_bytes > UINTPTR_MAX - a || right_bytes > UINTPTR_MAX - b)
        return 1;
    return a < b + right_bytes && b < a + left_bytes;
}
static int authorization_valid(
    const nus_fs_v3_format_target *target,
    const nus_fs_v3_format_authorization *authorization) {
    static const char phrase[] = NUS_FS_V3_FORMAT_CONFIRMATION;
    if (target == 0 || authorization == 0 ||
        target->partition_start_lba == 0u ||
        target->partition_blocks == 0u || target->block_size == 0u ||
        bytes_zero(target->device_identity, sizeof target->device_identity))
        return 0;
    if (authorization->confirmed_partition_start_lba !=
            target->partition_start_lba ||
        authorization->confirmed_partition_blocks != target->partition_blocks ||
        authorization->confirmed_block_size != target->block_size ||
        memcmp(authorization->confirmed_device_identity,
               target->device_identity, sizeof target->device_identity) != 0)
        return 0;
    if (memcmp(authorization->confirmation, phrase, sizeof phrase) != 0)
        return 0;
    return bytes_zero((const uint8_t *)authorization->confirmation +
        sizeof phrase, sizeof authorization->confirmation - sizeof phrase);
}
static void bitmap_set(uint8_t *bitmap, uint64_t block) {
    bitmap[(size_t)(block / 8u)] |= (uint8_t)(1u << (block % 8u));
}
static nus_fs_v3_format_result workspace_validate(
    const nus_fs_v3_format_workspace *w,
    size_t bitmap_bytes, size_t inode_bytes,
    size_t directory_bytes, size_t payload_bytes,
    size_t block_size,
    const nus_fs_journal_durable_device *durable,
    const nus_fs_v3_format_target *target,
    const nus_fs_v3_format_authorization *authorization,
    const nus_fs_v3_format_layout *layout) {
    if (w == 0 || w->bitmap_image == 0 || w->inode_table_image == 0 ||
        w->directory_image == 0 || w->metadata_payload_scratch == 0 ||
        w->journal_header_scratch == 0 || w->superblock_block_scratch == 0)
        return NUS_FS_V3_FORMAT_INVALID;
    if (w->bitmap_image_capacity < bitmap_bytes ||
        w->inode_table_image_capacity < inode_bytes ||
        w->directory_image_capacity < directory_bytes ||
        w->metadata_payload_capacity < payload_bytes ||
        w->journal_header_capacity < block_size ||
        w->superblock_block_capacity < block_size)
        return NUS_FS_V3_FORMAT_CAPACITY;
    /*
     * Workspace writes must never alias caller-owned control structures.
     * These objects are read again after the first workspace memset, so an
     * alias could corrupt geometry or authorization before the first device
     * write even though all workspace buffers are mutually disjoint.
     */
    if (ranges_overlap(w->bitmap_image, bitmap_bytes, durable, sizeof *durable) ||
        ranges_overlap(w->bitmap_image, bitmap_bytes, durable->device, sizeof *durable->device) ||
        ranges_overlap(w->bitmap_image, bitmap_bytes, target, sizeof *target) ||
        ranges_overlap(w->bitmap_image, bitmap_bytes, authorization, sizeof *authorization) ||
        ranges_overlap(w->bitmap_image, bitmap_bytes, layout, sizeof *layout) ||
        ranges_overlap(w->inode_table_image, inode_bytes, durable, sizeof *durable) ||
        ranges_overlap(w->inode_table_image, inode_bytes, durable->device, sizeof *durable->device) ||
        ranges_overlap(w->inode_table_image, inode_bytes, target, sizeof *target) ||
        ranges_overlap(w->inode_table_image, inode_bytes, authorization, sizeof *authorization) ||
        ranges_overlap(w->inode_table_image, inode_bytes, layout, sizeof *layout) ||
        ranges_overlap(w->directory_image, directory_bytes, durable, sizeof *durable) ||
        ranges_overlap(w->directory_image, directory_bytes, durable->device, sizeof *durable->device) ||
        ranges_overlap(w->directory_image, directory_bytes, target, sizeof *target) ||
        ranges_overlap(w->directory_image, directory_bytes, authorization, sizeof *authorization) ||
        ranges_overlap(w->directory_image, directory_bytes, layout, sizeof *layout) ||
        ranges_overlap(w->metadata_payload_scratch, payload_bytes, durable, sizeof *durable) ||
        ranges_overlap(w->metadata_payload_scratch, payload_bytes, durable->device, sizeof *durable->device) ||
        ranges_overlap(w->metadata_payload_scratch, payload_bytes, target, sizeof *target) ||
        ranges_overlap(w->metadata_payload_scratch, payload_bytes, authorization, sizeof *authorization) ||
        ranges_overlap(w->metadata_payload_scratch, payload_bytes, layout, sizeof *layout) ||
        ranges_overlap(w->journal_header_scratch, block_size, durable, sizeof *durable) ||
        ranges_overlap(w->journal_header_scratch, block_size, durable->device, sizeof *durable->device) ||
        ranges_overlap(w->journal_header_scratch, block_size, target, sizeof *target) ||
        ranges_overlap(w->journal_header_scratch, block_size, authorization, sizeof *authorization) ||
        ranges_overlap(w->journal_header_scratch, block_size, layout, sizeof *layout) ||
        ranges_overlap(w->superblock_block_scratch, block_size, durable, sizeof *durable) ||
        ranges_overlap(w->superblock_block_scratch, block_size, durable->device, sizeof *durable->device) ||
        ranges_overlap(w->superblock_block_scratch, block_size, target, sizeof *target) ||
        ranges_overlap(w->superblock_block_scratch, block_size, authorization, sizeof *authorization) ||
        ranges_overlap(w->superblock_block_scratch, block_size, layout, sizeof *layout))
        return NUS_FS_V3_FORMAT_ALIAS;

    if (ranges_overlap(w->bitmap_image, bitmap_bytes,
                       w->inode_table_image, inode_bytes) ||
        ranges_overlap(w->bitmap_image, bitmap_bytes,
                       w->directory_image, directory_bytes) ||
        ranges_overlap(w->inode_table_image, inode_bytes,
                       w->directory_image, directory_bytes) ||
        ranges_overlap(w->metadata_payload_scratch, payload_bytes,
                       w->bitmap_image, bitmap_bytes) ||
        ranges_overlap(w->metadata_payload_scratch, payload_bytes,
                       w->inode_table_image, inode_bytes) ||
        ranges_overlap(w->metadata_payload_scratch, payload_bytes,
                       w->directory_image, directory_bytes) ||
        ranges_overlap(w->journal_header_scratch, block_size,
                       w->bitmap_image, bitmap_bytes) ||
        ranges_overlap(w->journal_header_scratch, block_size,
                       w->inode_table_image, inode_bytes) ||
        ranges_overlap(w->journal_header_scratch, block_size,
                       w->directory_image, directory_bytes) ||
        ranges_overlap(w->journal_header_scratch, block_size,
                       w->metadata_payload_scratch, payload_bytes) ||
        ranges_overlap(w->superblock_block_scratch, block_size,
                       w->bitmap_image, bitmap_bytes) ||
        ranges_overlap(w->superblock_block_scratch, block_size,
                       w->inode_table_image, inode_bytes) ||
        ranges_overlap(w->superblock_block_scratch, block_size,
                       w->directory_image, directory_bytes) ||
        ranges_overlap(w->superblock_block_scratch, block_size,
                       w->metadata_payload_scratch, payload_bytes) ||
        ranges_overlap(w->superblock_block_scratch, block_size,
                       w->journal_header_scratch, block_size))
        return NUS_FS_V3_FORMAT_ALIAS;
    return NUS_FS_V3_FORMAT_OK;
}

nus_fs_v3_format_result nus_fs_format_v3_durable(
    const nus_fs_journal_durable_device *durable,
    const nus_fs_v3_format_target *target,
    const nus_fs_v3_format_authorization *authorization,
    const nus_fs_v3_format_layout *layout,
    const nus_fs_v3_format_workspace *workspace) {
    const nus_block_device *device;
    nus_fs_v3_metadata_tx_result tx;
    nus_fs_inode_v2 root;
    uint64_t bitmap_transfer64, inode_bytes64, directory_bytes64;
    uint64_t target_blocks, payload_bytes64;
    size_t bitmap_bytes, bitmap_transfer, inode_bytes, directory_bytes, payload_bytes;
    uint32_t block_size;

    if (durable == 0 || durable->device == 0 || durable->flush == 0 ||
        layout == 0 || target == 0 || authorization == 0 || workspace == 0)
        return NUS_FS_V3_FORMAT_INVALID;
    if (!authorization_valid(target, authorization))
        return NUS_FS_V3_FORMAT_NOT_AUTHORIZED;
    device = durable->device;
    if (nus_fs_v3_format_layout_validate(layout) != NUS_FS_V3_PLAN_OK)
        return NUS_FS_V3_FORMAT_LAYOUT;
    if (target->partition_blocks != layout->total_blocks ||
        target->block_size != layout->block_size ||
        device->total_blocks != target->partition_blocks ||
        device->block_size != target->block_size ||
        device->read_blocks == 0 || device->write_blocks == 0)
        return NUS_FS_V3_FORMAT_TARGET_MISMATCH;
    if (layout->bitmap_blocks > UINT64_MAX / layout->block_size ||
        layout->inode_table_blocks > UINT64_MAX / layout->block_size ||
        layout->directory_blocks > UINT64_MAX / layout->block_size)
        return NUS_FS_V3_FORMAT_LAYOUT;
    bitmap_transfer64 = layout->bitmap_blocks * (uint64_t)layout->block_size;
    inode_bytes64 = layout->inode_table_blocks * (uint64_t)layout->block_size;
    directory_bytes64 = layout->directory_blocks * (uint64_t)layout->block_size;
    if (bitmap_transfer64 > SIZE_MAX || inode_bytes64 > SIZE_MAX ||
        directory_bytes64 > SIZE_MAX || layout->bitmap_bytes > SIZE_MAX)
        return NUS_FS_V3_FORMAT_CAPACITY;
    bitmap_transfer = (size_t)bitmap_transfer64;
    bitmap_bytes = (size_t)layout->bitmap_bytes;
    inode_bytes = (size_t)inode_bytes64;
    directory_bytes = (size_t)directory_bytes64;
    target_blocks = layout->bitmap_blocks;
    if (layout->inode_table_blocks > UINT64_MAX - target_blocks)
        return NUS_FS_V3_FORMAT_LAYOUT;
    target_blocks += layout->inode_table_blocks;
    if (layout->directory_blocks > UINT64_MAX - target_blocks)
        return NUS_FS_V3_FORMAT_LAYOUT;
    target_blocks += layout->directory_blocks;
    if (target_blocks >= layout->journal_blocks ||
        target_blocks > UINT64_MAX / layout->block_size)
        return NUS_FS_V3_FORMAT_CAPACITY;
    payload_bytes64 = target_blocks * (uint64_t)layout->block_size;
    if (payload_bytes64 > SIZE_MAX) return NUS_FS_V3_FORMAT_CAPACITY;
    payload_bytes = (size_t)payload_bytes64;
    block_size = layout->block_size;
    {
        nus_fs_v3_format_result workspace_result = workspace_validate(
            workspace, bitmap_transfer, inode_bytes, directory_bytes,
            payload_bytes, block_size, durable, target, authorization, layout);
        if (workspace_result != NUS_FS_V3_FORMAT_OK)
            return workspace_result;
    }
    if (inode_bytes < NUS_FS_INODE_V2_RECORD_BYTES ||
        bitmap_bytes == 0u || bitmap_bytes > bitmap_transfer ||
        directory_bytes % NUS_FS_V3_DIRECTORY_RECORD_BYTES != 0u)
        return NUS_FS_V3_FORMAT_LAYOUT;

    memset(workspace->bitmap_image, 0, bitmap_transfer);
    for (uint64_t block = 0u; block < layout->data_start; ++block)
        bitmap_set(workspace->bitmap_image, block);
    if ((layout->total_blocks % 8u) != 0u) {
        unsigned valid = (unsigned)(layout->total_blocks % 8u);
        workspace->bitmap_image[bitmap_bytes - 1u] |= (uint8_t)(0xFFu << valid);
    }

    memset(workspace->inode_table_image, 0, inode_bytes);
    memset(&root, 0, sizeof root);
    root.metadata.inode_number = layout->root_inode;
    root.metadata.permissions = 0755u;
    root.metadata.link_count = 2u;
    root.metadata.type = NUS_FS_NODE_DIRECTORY;
    if (nus_fs_inode_v2_encode(&root, workspace->inode_table_image,
            inode_bytes) != NUS_FS_INODE_V2_OK)
        return NUS_FS_V3_FORMAT_LAYOUT;
    memset(workspace->directory_image, 0, directory_bytes);

    /* A fresh format starts with an explicitly empty journal header. */
    memset(workspace->journal_header_scratch, 0, block_size);
    if (nus_block_device_write(device, layout->journal_start, 1u,
            workspace->journal_header_scratch, block_size) != NUS_BLOCK_IO_OK ||
        durable->flush(durable->flush_context) != 0)
        return NUS_FS_V3_FORMAT_JOURNAL_INIT;

    tx = nus_fs_v3_metadata_commit_durable(durable, layout,
        workspace->bitmap_image, bitmap_transfer,
        workspace->inode_table_image, inode_bytes,
        workspace->directory_image, directory_bytes,
        workspace->metadata_payload_scratch, payload_bytes,
        workspace->journal_header_scratch, block_size, 1u);
    if (tx != NUS_FS_V3_METADATA_TX_OK)
        return NUS_FS_V3_FORMAT_METADATA;

    memset(workspace->superblock_block_scratch, 0, block_size);
    if (nus_fs_superblock_v3_encode(layout,
            workspace->superblock_block_scratch, block_size) != NUS_FS_SB_V3_OK)
        return NUS_FS_V3_FORMAT_SUPERBLOCK;
    if (nus_block_device_write(device, 0u, 1u,
            workspace->superblock_block_scratch, block_size) != NUS_BLOCK_IO_OK ||
        durable->flush(durable->flush_context) != 0)
        return NUS_FS_V3_FORMAT_DEVICE;
    return NUS_FS_V3_FORMAT_OK;
}
