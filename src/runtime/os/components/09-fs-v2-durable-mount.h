#ifndef NUSANTARA_COMPONENT_09_FS_V2_DURABLE_MOUNT_H
#define NUSANTARA_COMPONENT_09_FS_V2_DURABLE_MOUNT_H

#include "09-fs-mount-v2-format.h"
#include "09-directory-record-v2-io.h"
#include "09-filesystem-journal-batch.h"

/* Complete native v2 mount:
 * 1) read/decode superblock at LBA 0;
 * 2) recover a committed v1 or scoped v2 redo journal;
 * 3) load bitmap, inode table and the directory region recorded in the
 *    superblock;
 * 4) publish all live mount tables only after every stage validates.
 *
 * The caller exclusively reserves the journal range and supplies an
 * allow-list covering every v2 journal target. Caller-owned staging arrays
 * must be distinct from the live inode and directory arrays.
 */
typedef enum {
    NUS_FS_V2_FULL_MOUNT_OK = 0,
    NUS_FS_V2_FULL_MOUNT_INVALID = 1,
    NUS_FS_V2_FULL_MOUNT_SUPERBLOCK_IO = 2,
    NUS_FS_V2_FULL_MOUNT_FORMAT = 3,
    NUS_FS_V2_FULL_MOUNT_JOURNAL = 4,
    NUS_FS_V2_FULL_MOUNT_METADATA = 5,
    NUS_FS_V2_FULL_MOUNT_DIRECTORY = 6
} nus_fs_v2_full_mount_result;

nus_fs_v2_full_mount_result nus_fs_mount_v2_durable_with_directories(
    const nus_fs_journal_durable_device *durable,
    uint64_t journal_lba, uint64_t journal_blocks,
    const nus_fs_journal_range *allowed_ranges, size_t allowed_range_count,
    uint8_t *journal_payload_scratch, size_t journal_payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t *replayed_sequence,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *superblock_scratch, size_t superblock_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    nus_fs_v2_mount *mount_output,
    nus_fs_inode_v2_table *inode_table,
    nus_fs_directory_table *directories);

#endif
