#ifndef NUSANTARA_COMPONENT_09_FS_FILE_STAGE_STREAM_H
#define NUSANTARA_COMPONENT_09_FS_FILE_STAGE_STREAM_H
#include "09-block-bitmap.h"
#include "09-filesystem-journal-batch.h"
#include "09-file-data-io.h"

typedef int (*nus_fs_source_read_at_fn)(
 void *context,uint64_t offset,void *buffer,size_t requested,size_t *bytes_read);
typedef enum {
 NUS_FS_STREAM_STAGE_OK=0,
 NUS_FS_STREAM_STAGE_INVALID=1,
 NUS_FS_STREAM_STAGE_CAPACITY=2,
 NUS_FS_STREAM_STAGE_NO_SPACE=3,
 NUS_FS_STREAM_STAGE_EXTENTS=4,
 NUS_FS_STREAM_STAGE_SOURCE=5,
 NUS_FS_STREAM_STAGE_HASH_MISMATCH=6,
 NUS_FS_STREAM_STAGE_DATA_IO=7,
 NUS_FS_STREAM_STAGE_FLUSH=8,
 NUS_FS_STREAM_STAGE_MAP_IO=9,
 NUS_FS_STREAM_STAGE_ROLLBACK=10
} nus_fs_stream_stage_result;

/*
 * Stream a source file into newly reserved blocks without holding the whole
 * file in RAM. The source callback must return exactly the requested bytes.
 * SHA-256 is computed while copying; data is flushed before the extent map,
 * then the map is flushed. On failure all new bitmap allocations are released.
 * Metadata remains unpublished; a later redo-journal transaction must publish
 * the bitmap/inode/directory images atomically.
 */
nus_fs_stream_stage_result nus_fs_file_stage_durable_stream(
 const nus_fs_journal_durable_device *durable,
 nus_fs_block_bitmap *allocator,uint64_t first_data_lba,
 nus_fs_source_read_at_fn read_at,void *source_context,uint64_t file_size,
 const uint8_t expected_sha256[32],
 nus_fs_data_extent *extent_scratch,size_t extent_capacity,
 uint8_t *map_scratch,size_t map_scratch_capacity,
 uint8_t *block_scratch,size_t block_scratch_capacity,
 uint64_t *extent_map_lba_out,uint64_t *extent_map_blocks_out,
 size_t *extent_count_out,uint64_t *data_blocks_written_out);
#endif
