#ifndef NUSANTARA_COMPONENT_09_FILESYSTEM_NAMESPACE_BATCH_H
#define NUSANTARA_COMPONENT_09_FILESYSTEM_NAMESPACE_BATCH_H

#include "09-filesystem-journal-batch.h"
#include "09-inode-v2-table-io.h"
#include "09-directory-record-io.h"

typedef enum {
    NUS_FS_NAMESPACE_BATCH_OK = 0,
    NUS_FS_NAMESPACE_BATCH_INVALID = 1,
    NUS_FS_NAMESPACE_BATCH_NAMESPACE = 2,
    NUS_FS_NAMESPACE_BATCH_STORAGE = 3
} nus_fs_namespace_batch_result;

/* Atomically publishes a new inode-v2 record and its directory entry through
 * one durable multi-target redo transaction. All candidate arrays and buffers
 * are caller-owned. inode_lba/inode_blocks and directory_lba/directory_blocks
 * must be exclusive, non-overlapping reserved metadata ranges. */
nus_fs_namespace_batch_result nus_fs_namespace_create_journaled_durable(
    const nus_fs_journal_durable_device *durable,
    uint64_t root_inode, uint64_t inode_lba, uint64_t inode_blocks,
    uint64_t directory_lba, uint64_t directory_blocks,
    nus_fs_inode_v2_table *inodes, nus_fs_directory_table *directories,
    nus_fs_inode_v2_slot *candidate_inode_slots, size_t candidate_inode_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    const nus_fs_inode_v2 *new_inode, uint64_t parent_inode,
    const char *name, size_t name_length,
    uint8_t *payload, size_t payload_capacity,
    uint8_t *journal_scratch, size_t journal_scratch_capacity,
    uint64_t journal_lba, uint64_t journal_blocks, uint64_t sequence);

/* Atomically removes a file/symlink or empty directory from both inode and
 * directory tables. Root and immutable nodes are protected; no recursive
 * deletion or data/extent block reclamation is performed. */
nus_fs_namespace_batch_result nus_fs_namespace_unlink_journaled_durable(
    const nus_fs_journal_durable_device *durable,
    uint64_t root_inode, uint64_t inode_lba, uint64_t inode_blocks,
    uint64_t directory_lba, uint64_t directory_blocks,
    nus_fs_inode_v2_table *inodes, nus_fs_directory_table *directories,
    nus_fs_inode_v2_slot *candidate_inode_slots, size_t candidate_inode_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    uint64_t parent_inode, const char *name, size_t name_length,
    uint8_t *payload, size_t payload_capacity,
    uint8_t *journal_scratch, size_t journal_scratch_capacity,
    uint64_t journal_lba, uint64_t journal_blocks, uint64_t sequence);

#endif
