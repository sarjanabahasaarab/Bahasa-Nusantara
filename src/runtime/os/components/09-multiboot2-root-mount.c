#include "09-multiboot2-root-mount.h"

nus_mb2_root_mount_result nus_mb2_mount_root_filesystem(
    const void *multiboot_info, size_t multiboot_info_bytes,
    const nus_mb2_root_mount_workspace *w) {
    nus_mb2_root_device root;
    nus_mb2_root_result parsed;
    nus_fs_v3_partuuid_mount_result mounted;
    if (w == 0 || w->parent_device == 0 || w->gpt_workspace == 0 ||
        w->partition_context == 0 || w->partition_device == 0 ||
        w->partition == 0 || w->mount == 0 || w->inode_table == 0 ||
        w->directories == 0 || w->partition_status == 0 ||
        w->filesystem_status == 0)
        return NUS_MB2_ROOT_MOUNT_INVALID;
    parsed = nus_mb2_parse_root_device(multiboot_info, multiboot_info_bytes, &root);
    if (parsed != NUS_MB2_ROOT_OK) return NUS_MB2_ROOT_MOUNT_INVALID;
    if (root.kind == NUS_MB2_ROOT_NONE) return NUS_MB2_ROOT_MOUNT_NO_ROOT;
    if (root.kind != NUS_MB2_ROOT_PARTUUID)
        return NUS_MB2_ROOT_MOUNT_UNSUPPORTED_ROOT;
    mounted = nus_fs_mount_v3_from_partuuid(
        w->parent_device, root.partuuid, NUS_MB2_ROOT_PARTUUID_LENGTH,
        w->gpt_workspace, w->parent_flush_context, w->parent_flush,
        w->partition_context, w->partition_device, w->partition,
        w->journal_payload_scratch, w->journal_payload_capacity,
        w->journal_header_scratch, w->journal_header_capacity,
        w->bitmap_buffer, w->bitmap_capacity,
        w->io_scratch, w->io_scratch_capacity,
        w->inode_scratch, w->inode_scratch_capacity,
        w->directory_scratch, w->directory_scratch_capacity,
        w->extent_map_scratch, w->extent_map_scratch_capacity,
        w->extent_scratch, w->extent_capacity,
        w->extent_claim_bitmap, w->extent_claim_bitmap_capacity,
        w->mount, w->inode_table,
        w->candidate_inode_slots, w->candidate_inode_capacity,
        w->directories, w->candidate_directory_entries,
        w->candidate_directory_capacity, w->replayed_sequence,
        w->partition_status, w->filesystem_status);
    if (mounted == NUS_FS_V3_PARTUUID_MOUNT_PARTITION_DISCOVERY)
        return NUS_MB2_ROOT_MOUNT_PARTITION;
    if (mounted != NUS_FS_V3_PARTUUID_MOUNT_OK)
        return NUS_MB2_ROOT_MOUNT_FILESYSTEM;
    return NUS_MB2_ROOT_MOUNT_OK;
}
