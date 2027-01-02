#ifndef NUSANTARA_COMPONENT_09_FS_MOUNT_V2_H
#define NUSANTARA_COMPONENT_09_FS_MOUNT_V2_H

#include "09-fs-mount.h"
#include "09-filesystem-journal.h"
#include "09-filesystem-journal-batch.h"
#include "09-inode-v2-table-io.h"
#include "09-directory-record-v2-io.h"

typedef enum {
    NUS_FS_MOUNT_V2_OK = 0,
    NUS_FS_MOUNT_V2_INVALID = 1,
    NUS_FS_MOUNT_V2_BASE_MOUNT = 2,
    NUS_FS_MOUNT_V2_INODE_TABLE = 3,
    NUS_FS_MOUNT_V2_JOURNAL_RECOVERY = 4,
    NUS_FS_MOUNT_V2_DIRECTORY = 5
} nus_fs_mount_v2_result;

/*
 * Mounts the existing superblock/bitmap metadata, then loads the inode v2
 * table from the inode region described by that superblock. inode_scratch
 * must hold inode_table_blocks * device->block_size bytes. Both output
 * descriptors remain unchanged unless every stage succeeds.
 */
nus_fs_mount_v2_result nus_fs_mount_metadata_v2(
    const nus_block_device *device, const nus_fs_layout *layout,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table);

/*
 * Recovery-first mount entry point. The caller supplies the reserved journal
 * region and a scratch buffer large enough for its largest permitted payload.
 * A committed redo transaction is replayed before the superblock/bitmap/inode
 * metadata is read. The journal range must be reserved and must not overlap
 * filesystem metadata or file data.
 *
 * The journal v1 protocol relies on ordered block writes and atomic header
 * block writes supplied by the device callback. This function does not add
 * hardware flush/barrier guarantees. Outputs are only published after both
 * recovery and the ordinary v2 mount succeed.
 */
nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_journal(
    const nus_block_device *device, const nus_fs_layout *layout,
    uint64_t journal_lba, uint64_t journal_blocks,
    uint8_t *journal_scratch, size_t journal_scratch_capacity,
    uint64_t *replayed_sequence,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table);

/* Mount v2 and load the persistent directory index after inode validation.
 * The inode slot scratch array must hold inode_table->capacity entries.
 * candidate_directory_entries must hold directories->capacity entries.
 * The directory region is caller-reserved and must not overlap other metadata. */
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

/* Durable recovery followed by atomic inode + directory publication. The
 * allowed journal ranges must include every metadata target the journal may
 * replay, including the caller-reserved directory region. */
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

#endif
