#ifndef NUSANTARA_COMPONENT_09_FS_V3_FILE_PUBLISH_H
#define NUSANTARA_COMPONENT_09_FS_V3_FILE_PUBLISH_H
#include "09-fs-mount-v3.h"
#include "09-fs-v3-metadata-transaction.h"

typedef struct {
 uint8_t *bitmap_image; size_t bitmap_capacity;
 uint8_t *inode_image; size_t inode_capacity;
 uint8_t *directory_image; size_t directory_capacity;
 uint8_t *payload_scratch; size_t payload_capacity;
 uint8_t *journal_header_scratch; size_t journal_header_capacity;
 uint8_t *extent_map_scratch; size_t extent_map_scratch_capacity;
 nus_fs_data_extent *extent_scratch; size_t extent_capacity;
 nus_fs_inode_v2_slot *candidate_inode_slots; size_t candidate_inode_capacity;
 nus_fs_directory_entry *candidate_directory_entries; size_t candidate_directory_capacity;
} nus_fs_v3_file_publish_workspace;

typedef enum {
 NUS_FS_V3_FILE_PUBLISH_OK=0,
 NUS_FS_V3_FILE_PUBLISH_INVALID=1,
 NUS_FS_V3_FILE_PUBLISH_CAPACITY=2,
 NUS_FS_V3_FILE_PUBLISH_PARENT=3,
 NUS_FS_V3_FILE_PUBLISH_DUPLICATE=4,
 NUS_FS_V3_FILE_PUBLISH_INODE_FULL=5,
 NUS_FS_V3_FILE_PUBLISH_EXTENT=6,
 NUS_FS_V3_FILE_PUBLISH_METADATA=7,
 NUS_FS_V3_FILE_PUBLISH_JOURNAL=8,
 NUS_FS_V3_FILE_PUBLISH_RECOVERY_REQUIRED=9
} nus_fs_v3_file_publish_result;

/*
 * Publish one already-staged regular file atomically. The caller must have
 * reserved its data and extent-map blocks in mount->allocator, written both
 * to the partition, and flushed stable media. This function verifies the
 * on-disk extent map and allocation bits, prepares candidate bitmap/inode/
 * directory images, and commits all metadata in one redo-journal transaction.
 *
 * On every pre-commit error, the caller retains staged allocations and must
 * either retry or release them. Once the journal commit is attempted, any error
 * marks the mount unavailable; remount/recovery is mandatory before reuse.
 * Caller must hold the filesystem's exclusive mutation lock for the duration.
 */
nus_fs_v3_file_publish_result nus_fs_v3_publish_empty_directory(
 const nus_fs_journal_durable_device *durable,nus_fs_v3_mount *mount,
 nus_fs_inode_v2_table *inode_table,nus_fs_directory_table *directories,
 uint64_t root_inode,uint64_t parent_inode,
 const char *name,size_t name_length,
 uint64_t created_ns,uint64_t modified_ns,
 uint32_t owner_id,uint32_t group_id,uint32_t permissions,
 uint64_t last_committed_sequence,uint64_t sequence,
 nus_fs_v3_file_publish_workspace *workspace,
 uint64_t *new_inode_number_out);

nus_fs_v3_file_publish_result nus_fs_v3_publish_staged_regular_file(
 const nus_fs_journal_durable_device *durable,
 nus_fs_v3_mount *mount,
 nus_fs_inode_v2_table *inode_table,
 nus_fs_directory_table *directories,
 uint64_t root_inode,uint64_t parent_inode,
 const char *name,size_t name_length,
 uint64_t file_size,uint64_t created_ns,uint64_t modified_ns,
 uint32_t owner_id,uint32_t group_id,uint32_t permissions,
 uint64_t extent_map_lba,uint64_t extent_map_blocks,
 uint64_t last_committed_sequence,uint64_t sequence,
 nus_fs_v3_file_publish_workspace *workspace,
 uint64_t *new_inode_number_out);

/*
 * Atomically unlink a regular file, symlink, or empty directory and reclaim
 * its data and extent-map blocks. Bitmap, inode and directory images are
 * committed together; a crash cannot expose freed blocks while the inode
 * still references them. Hard links and recursive directory removal are
 * deliberately rejected. Caller holds the exclusive mutation lock.
 */
nus_fs_v3_file_publish_result nus_fs_v3_unlink_and_reclaim(
 const nus_fs_journal_durable_device *durable,
 nus_fs_v3_mount *mount,
 nus_fs_inode_v2_table *inode_table,
 nus_fs_directory_table *directories,
 uint64_t root_inode,uint64_t parent_inode,
 const char *name,size_t name_length,
 uint64_t last_committed_sequence,uint64_t sequence,
 nus_fs_v3_file_publish_workspace *workspace);
#endif
