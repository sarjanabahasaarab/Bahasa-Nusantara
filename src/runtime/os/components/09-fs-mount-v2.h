#ifndef NUSANTARA_COMPONENT_09_FS_MOUNT_V2_H
#define NUSANTARA_COMPONENT_09_FS_MOUNT_V2_H

#include "09-fs-mount.h"
#include "09-filesystem-journal.h"
#include "09-filesystem-journal-batch.h"
#include "09-inode-v2-table-io.h"
#include "09-directory-record-v2-io.h"
#include "09-fs-superblock-v2.h"

typedef enum {
    NUS_FS_MOUNT_V2_OK = 0,
    NUS_FS_MOUNT_V2_INVALID = 1,
    NUS_FS_MOUNT_V2_BASE_MOUNT = 2,
    NUS_FS_MOUNT_V2_INODE_TABLE = 3,
    NUS_FS_MOUNT_V2_JOURNAL_RECOVERY = 4,
    NUS_FS_MOUNT_V2_DIRECTORY = 5
} nus_fs_mount_v2_result;

nus_fs_mount_v2_result nus_fs_mount_metadata_v2(
    const nus_block_device *device, const nus_fs_layout *layout,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table);

nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_journal(
    const nus_block_device *device, const nus_fs_layout *layout,
    uint64_t journal_lba, uint64_t journal_blocks,
    uint8_t *journal_scratch, size_t journal_scratch_capacity,
    uint64_t *replayed_sequence,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table);

nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_directories(
    const nus_block_device *device, const nus_fs_layout *layout,
    uint64_t directory_lba, uint64_t directory_blocks,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table,
    nus_fs_directory_table *directories);

nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_durable_journal_and_directories(
    const nus_fs_journal_durable_device *durable, const nus_fs_layout *layout,
    uint64_t journal_lba, uint64_t journal_blocks,
    const nus_fs_journal_range *allowed_ranges, size_t allowed_range_count,
    uint8_t *journal_payload_scratch, size_t journal_payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t *replayed_sequence,
    uint64_t directory_lba, uint64_t directory_blocks,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table,
    nus_fs_directory_table *directories);

/* Uses the directory region from an already decoded and validated v2
 * superblock. The caller must decode that superblock from the same device
 * before calling. Legacy v2 superblocks without directory fields are rejected. */
nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_superblock_directories(
    const nus_block_device *device, const nus_fs_layout *layout,
    const nus_fs_superblock_v2 *superblock,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table,
    nus_fs_directory_table *directories);

#endif
