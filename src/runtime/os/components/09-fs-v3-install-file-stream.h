#ifndef NUSANTARA_COMPONENT_09_FS_V3_INSTALL_FILE_STREAM_H
#define NUSANTARA_COMPONENT_09_FS_V3_INSTALL_FILE_STREAM_H
#include "09-fs-file-stage-stream.h"
#include "09-fs-v3-file-publish.h"

typedef struct {
 nus_fs_data_extent *stage_extents; size_t stage_extent_capacity;
 uint8_t *stage_map_scratch; size_t stage_map_scratch_capacity;
 uint8_t *stage_block_scratch; size_t stage_block_scratch_capacity;
 nus_fs_v3_file_publish_workspace *publish_workspace;
} nus_fs_v3_stream_install_workspace;

typedef enum {
 NUS_FS_V3_STREAM_INSTALL_OK=0,
 NUS_FS_V3_STREAM_INSTALL_INVALID=1,
 NUS_FS_V3_STREAM_INSTALL_STAGE_FAILED=2,
 NUS_FS_V3_STREAM_INSTALL_PUBLISH_FAILED=3,
 NUS_FS_V3_STREAM_INSTALL_ROLLBACK_FAILED=4,
 NUS_FS_V3_STREAM_INSTALL_RECOVERY_REQUIRED=5
} nus_fs_v3_stream_install_result;

/*
 * End-to-end regular-file path: stream source -> SHA-256 verify -> allocate
 * data/map -> flush -> atomically publish inode/directory/bitmap metadata.
 * The caller must hold the exclusive filesystem mutation lock.
 */
nus_fs_v3_stream_install_result nus_fs_v3_install_regular_file_stream(
 const nus_fs_journal_durable_device *durable,nus_fs_v3_mount *mount,
 nus_fs_inode_v2_table *inode_table,nus_fs_directory_table *directories,
 uint64_t root_inode,uint64_t parent_inode,
 const char *name,size_t name_length,
 uint64_t file_size,uint64_t created_ns,uint64_t modified_ns,
 uint32_t owner_id,uint32_t group_id,uint32_t permissions,
 nus_fs_source_read_at_fn read_at,void *source_context,
 const uint8_t expected_sha256[32],
 uint64_t last_committed_sequence,uint64_t sequence,
 nus_fs_v3_stream_install_workspace *workspace,
 uint64_t *new_inode_number_out,
 nus_fs_stream_stage_result *stage_error_out,
 nus_fs_v3_file_publish_result *publish_error_out);
#endif
