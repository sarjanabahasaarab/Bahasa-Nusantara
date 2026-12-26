#ifndef NUSANTARA_COMPONENT_20_FS_MOUNT_V3_PARTUUID_H
#define NUSANTARA_COMPONENT_20_FS_MOUNT_V3_PARTUUID_H

#include "09-fs-mount-v3.h"
#include "20-gpt-partition-device.h"

typedef enum {
    NUS_FS_V3_PARTUUID_MOUNT_OK = 0,
    NUS_FS_V3_PARTUUID_MOUNT_INVALID = 1,
    NUS_FS_V3_PARTUUID_MOUNT_PARTITION_DISCOVERY = 2,
    NUS_FS_V3_PARTUUID_MOUNT_FILESYSTEM = 3
} nus_fs_v3_partuuid_mount_result;

/*
 * Resolve a GPT PARTUUID, create a bounded partition-relative device, then
 * perform the existing recovery-first NUSFS v3 durable mount on that slice.
 *
 * The parent device, its callback context, the returned partition context,
 * the returned slice descriptor and every caller-provided workspace/output
 * must outlive the mounted filesystem. partition_context_out, slice_out and
 * partition_out are published only when the filesystem mount succeeds.
 *
 * The parent disk is never formatted or written by partition discovery.
 * Journal recovery may write only to validated NUSFS metadata/data ranges
 * within the selected partition, as enforced by the existing scoped recovery.
 *
 * All memory is caller-owned. Output objects must be pairwise disjoint and
 * must not alias the parent descriptor, PARTUUID bytes or GPT workspace.
 * Filesystem scratch buffers and candidate arrays retain the disjointness
 * requirements of nus_fs_mount_v3_durable.
 */
nus_fs_v3_partuuid_mount_result nus_fs_mount_v3_from_partuuid(
    const nus_block_device *parent,
    const char *partuuid,
    size_t partuuid_length,
    nus_gpt_device_workspace *gpt_workspace,
    void *parent_flush_context,
    nus_partition_flush_fn parent_flush,
    nus_partition_block_device_context *partition_context_out,
    nus_block_device *partition_device_out,
    nus_gpt_partition_info *partition_out,
    uint8_t *journal_payload_scratch, size_t journal_payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *io_scratch, size_t io_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    uint8_t *extent_map_scratch, size_t extent_map_scratch_capacity,
    nus_fs_data_extent *extent_scratch, size_t extent_capacity,
    uint8_t *extent_claim_bitmap, size_t extent_claim_bitmap_capacity,
    nus_fs_v3_mount *mount_output,
    nus_fs_inode_v2_table *inode_table,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    uint64_t *replayed_sequence,
    nus_gpt_status *partition_status,
    nus_fs_v3_mount_result *filesystem_status);

#endif
