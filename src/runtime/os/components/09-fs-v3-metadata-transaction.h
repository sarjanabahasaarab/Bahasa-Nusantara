#ifndef NUSANTARA_COMPONENT_09_FS_V3_METADATA_TRANSACTION_H
#define NUSANTARA_COMPONENT_09_FS_V3_METADATA_TRANSACTION_H
#include "09-filesystem-journal-batch.h"
#include "09-fs-format-v3-plan.h"

typedef enum {
    NUS_FS_V3_METADATA_TX_OK = 0,
    NUS_FS_V3_METADATA_TX_INVALID = 1,
    NUS_FS_V3_METADATA_TX_LAYOUT = 2,
    NUS_FS_V3_METADATA_TX_BITMAP = 3,
    NUS_FS_V3_METADATA_TX_CAPACITY = 4,
    NUS_FS_V3_METADATA_TX_ALIAS = 5,
    NUS_FS_V3_METADATA_TX_JOURNAL = 6
} nus_fs_v3_metadata_tx_result;

/*
 * Atomically commits complete bitmap, inode-table, and directory-region
 * images as one redo-journal transaction. The three images must already be
 * fully encoded and semantically validated by the caller. Data blocks and
 * extent-map payloads must be flushed before this metadata commit.
 *
 * The bitmap image is block-rounded: its first layout->bitmap_bytes contain
 * bitmap bits and any remaining bytes through bitmap_blocks*block_size must
 * be zero. Metadata bits [0,data_start) and padding bits beyond total_blocks
 * must be allocated.
 *
 * The journal must have room for all three target images plus its header.
 * sequence must be non-zero and monotonically managed by the caller.
 * All source images, payload_scratch, and journal_header_scratch must be
 * disjoint. This routine never formats a device or changes the superblock.
 */
nus_fs_v3_metadata_tx_result nus_fs_v3_metadata_commit_durable(
    const nus_fs_journal_durable_device *durable,
    const nus_fs_v3_format_layout *layout,
    const uint8_t *bitmap_image, size_t bitmap_image_capacity,
    const uint8_t *inode_table_image, size_t inode_table_image_capacity,
    const uint8_t *directory_image, size_t directory_image_capacity,
    uint8_t *payload_scratch, size_t payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t sequence);

#endif
