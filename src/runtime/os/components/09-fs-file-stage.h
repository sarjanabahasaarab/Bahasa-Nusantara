#ifndef NUSANTARA_COMPONENT_09_FS_FILE_STAGE_H
#define NUSANTARA_COMPONENT_09_FS_FILE_STAGE_H
#include "09-block-bitmap.h"
#include "09-filesystem-journal-batch.h"
#include "09-file-data-io.h"

/*
 * Stage file bytes and their extent map in blocks reserved by the live bitmap.
 * Data and map are flushed before success is published to the caller. On any
 * error all newly reserved bitmap blocks are released; partially written bytes
 * remain unreachable because inode/directory metadata is not committed here.
 * Caller must atomically publish the updated bitmap and inode via
 * nus_fs_v3_metadata_commit_durable only after this function succeeds.
 */
typedef enum {
    NUS_FS_FILE_STAGE_OK = 0,
    NUS_FS_FILE_STAGE_INVALID = 1,
    NUS_FS_FILE_STAGE_CAPACITY = 2,
    NUS_FS_FILE_STAGE_NO_SPACE = 3,
    NUS_FS_FILE_STAGE_EXTENTS = 4,
    NUS_FS_FILE_STAGE_DATA_IO = 5,
    NUS_FS_FILE_STAGE_FLUSH = 6,
    NUS_FS_FILE_STAGE_MAP_IO = 7,
    NUS_FS_FILE_STAGE_ROLLBACK = 8
} nus_fs_file_stage_result;

nus_fs_file_stage_result nus_fs_file_stage_durable(
    const nus_fs_journal_durable_device *durable,
    nus_fs_block_bitmap *allocator,
    uint64_t first_data_lba,
    const void *file_bytes, size_t file_length,
    nus_fs_data_extent *extent_scratch, size_t extent_capacity,
    uint8_t *map_scratch, size_t map_scratch_capacity,
    uint8_t *block_scratch, size_t block_scratch_capacity,
    uint64_t *extent_map_lba_out, uint64_t *extent_map_blocks_out,
    size_t *extent_count_out, uint64_t *data_blocks_written_out);
#endif
