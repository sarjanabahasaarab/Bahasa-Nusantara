#ifndef NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_V2_DURABLE_IO_H
#define NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_V2_DURABLE_IO_H
#include "09-directory-record-v2.h"
#include "09-filesystem-journal-batch.h"
#include "09-fs-format-v3-plan.h"

typedef enum {
    NUS_FS_DIR_V2_DURABLE_OK = 0,
    NUS_FS_DIR_V2_DURABLE_INVALID = 1,
    NUS_FS_DIR_V2_DURABLE_LAYOUT = 2,
    NUS_FS_DIR_V2_DURABLE_TABLE = 3,
    NUS_FS_DIR_V2_DURABLE_INODE = 4,
    NUS_FS_DIR_V2_DURABLE_NAME = 5,
    NUS_FS_DIR_V2_DURABLE_CAPACITY = 6,
    NUS_FS_DIR_V2_DURABLE_JOURNAL = 7
} nus_fs_directory_v2_durable_result;

/*
 * Atomically persists the complete directory-v2 region as one redo-journal
 * target. The inode table must already contain every child and directory
 * parent inode. No inode or bitmap changes are performed by this operation.
 *
 * payload_scratch and journal_header_scratch are caller-owned and disjoint.
 * The directory region must fit inside journal payload capacity (journal
 * blocks minus its header block). sequence must be non-zero and monotonic
 * relative to the caller's filesystem transaction sequence.
 */
nus_fs_directory_v2_durable_result nus_fs_directory_records_v2_commit_durable(
    const nus_fs_journal_durable_device *durable,
    const nus_fs_v3_format_layout *layout,
    const nus_fs_inode_v2_table *inodes,
    const nus_fs_directory_table *directories,
    uint8_t *payload_scratch, size_t payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t sequence);

#endif
