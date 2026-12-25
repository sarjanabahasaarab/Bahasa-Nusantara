#ifndef NUSANTARA_COMPONENT_09_FS_MOUNT_V3_H
#define NUSANTARA_COMPONENT_09_FS_MOUNT_V3_H
#include "09-block-bitmap.h"
#include "09-directory-record-v2-io.h"
#include "09-filesystem-journal-batch.h"
#include "09-fs-superblock-v3.h"
#include "09-inode-v2-table-io.h"
#include "09-inode-extent-map-io.h"

typedef struct {
    int mounted;
    nus_fs_v3_format_layout layout;
    nus_fs_block_bitmap allocator;
} nus_fs_v3_mount;

typedef enum {
    NUS_FS_V3_MOUNT_OK = 0,
    NUS_FS_V3_MOUNT_INVALID = 1,
    NUS_FS_V3_MOUNT_SUPERBLOCK_IO = 2,
    NUS_FS_V3_MOUNT_SUPERBLOCK_FORMAT = 3,
    NUS_FS_V3_MOUNT_DEVICE_MISMATCH = 4,
    NUS_FS_V3_MOUNT_JOURNAL_RECOVERY = 5,
    NUS_FS_V3_MOUNT_BITMAP_IO = 6,
    NUS_FS_V3_MOUNT_BITMAP_CORRUPT = 7,
    NUS_FS_V3_MOUNT_INODE_TABLE = 8,
    NUS_FS_V3_MOUNT_INODE_EXTENT = 9,
    NUS_FS_V3_MOUNT_DIRECTORY = 10,
    NUS_FS_V3_MOUNT_EXTENT_MAP = 11
} nus_fs_v3_mount_result;

/*
 * Recovery-first, read-only filesystem v3 mount. device must be a partition-
 * relative block device whose total_blocks exactly matches the superblock.
 * The scoped journal allowlist excludes the superblock and journal itself.
 *
 * Scratch buffers and candidate arrays are caller-owned and must be disjoint
 * from live output arrays. extent_map_scratch, extent_claim_bitmap, and
 * bitmap_buffer must also be pairwise disjoint. bitmap_buffer must be fresh
 * scratch, then remains owned by the mounted allocator for the mount lifetime. Live mount, inode table, directory
 * table, and replayed_sequence are published only after every stage succeeds.
 */
nus_fs_v3_mount_result nus_fs_mount_v3_durable(
    const nus_fs_journal_durable_device *durable,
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
    uint64_t *replayed_sequence);

#endif
