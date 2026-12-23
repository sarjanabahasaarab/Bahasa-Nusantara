#ifndef NUSANTARA_COMPONENT_09_FILESYSTEM_NAMESPACE_IO_H
#define NUSANTARA_COMPONENT_09_FILESYSTEM_NAMESPACE_IO_H

#include "09-filesystem-namespace.h"
#include "09-directory-record-io.h"

typedef enum {
    NUS_FS_NAMESPACE_IO_OK = 0,
    NUS_FS_NAMESPACE_IO_INVALID = 1,
    NUS_FS_NAMESPACE_IO_NAMESPACE = 2,
    NUS_FS_NAMESPACE_IO_STORAGE = 3
} nus_fs_namespace_io_result;

/* Persist a same-directory rename using a candidate table. The caller owns
 * candidate_entries and reserves the complete directory metadata LBA range.
 * The live in-memory table is published only after the block-device callback
 * reports success. A device may still have partially written before failure;
 * this operation is not journaled or crash-atomic. */
nus_fs_namespace_io_result nus_fs_namespace_rename_persist(
    const nus_block_device *device, uint64_t metadata_lba,
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_entries, size_t candidate_capacity,
    uint8_t *io_buffer, size_t io_buffer_capacity,
    uint64_t *blocks_written, uint64_t parent_inode,
    const char *old_name, size_t old_length,
    const char *new_name, size_t new_length);

#endif
