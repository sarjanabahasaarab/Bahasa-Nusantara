#ifndef NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_V2_IO_H
#define NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_V2_IO_H
#include "09-directory-record-io.h"
#include "09-directory-record-v2.h"
/* Read-only loader for a caller-validated, partition-relative directory region.
 * Live directory entries are published only after the complete region validates. */
nus_fs_directory_io_result nus_fs_directory_records_v2_load(
    const nus_block_device *device, uint64_t metadata_lba,
    uint64_t metadata_blocks, const nus_fs_inode_v2_table *inodes,
    nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_entries, size_t candidate_capacity,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_read);
#endif
