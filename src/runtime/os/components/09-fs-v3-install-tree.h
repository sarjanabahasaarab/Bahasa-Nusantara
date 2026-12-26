#ifndef NUSANTARA_COMPONENT_09_FS_V3_INSTALL_TREE_H
#define NUSANTARA_COMPONENT_09_FS_V3_INSTALL_TREE_H
#include "09-fs-v3-install-file-stream.h"

#define NUS_FS_V3_INSTALL_TREE_MAX_ENTRIES 100000u
typedef enum {
 NUS_FS_V3_MANIFEST_DIRECTORY=1,
 NUS_FS_V3_MANIFEST_REGULAR_FILE=2
} nus_fs_v3_manifest_kind;
typedef struct {
 const char *path;
 size_t path_length;
 nus_fs_v3_manifest_kind kind;
 uint64_t size;
 uint32_t mode;
 uint8_t sha256[32];
} nus_fs_v3_manifest_entry;
typedef struct {
 const char *path;
 size_t path_length;
 uint64_t inode_number;
} nus_fs_v3_directory_binding;
typedef int (*nus_fs_v3_source_open_fn)(
 void *context,const char *path,size_t path_length,void **source,uint64_t *size);
typedef void (*nus_fs_v3_source_close_fn)(void *context,void *source);

typedef enum {
 NUS_FS_V3_TREE_INSTALL_OK=0,
 NUS_FS_V3_TREE_INSTALL_INVALID=1,
 NUS_FS_V3_TREE_INSTALL_MANIFEST_INVALID=2,
 NUS_FS_V3_TREE_INSTALL_PARENT_MISSING=3,
 NUS_FS_V3_TREE_INSTALL_SOURCE=4,
 NUS_FS_V3_TREE_INSTALL_DIRECTORY=5,
 NUS_FS_V3_TREE_INSTALL_FILE=6,
 NUS_FS_V3_TREE_INSTALL_RECOVERY_REQUIRED=7,
 NUS_FS_V3_TREE_INSTALL_CAPACITY=8
} nus_fs_v3_tree_install_result;

typedef struct {
 nus_fs_v3_directory_binding *directories;
 size_t directory_capacity;
 nus_fs_v3_stream_install_workspace *file_workspace;
} nus_fs_v3_tree_install_workspace;

/*
 * Install a pre-verified manifest into a fresh/inactive filesystem. Entries
 * must be sorted by POSIX relative path; directories must precede descendants.
 * This function preflights the entire tree before the first disk write.
 *
 * Each directory and file is committed in its own durable metadata transaction.
 * If a later entry fails, earlier entries remain committed on this target.
 * The caller must therefore install into an inactive/new root partition and
 * must not switch the boot entry unless this function returns OK.
 *
 * Manifest signature/trust-root verification is performed by the release
 * verifier before these entries are passed in. File bytes are still checked
 * against each SHA-256 value by the streaming stage during installation.
 */
nus_fs_v3_tree_install_result nus_fs_v3_install_manifest_tree(
 const nus_fs_journal_durable_device *durable,nus_fs_v3_mount *mount,
 nus_fs_inode_v2_table *inode_table,nus_fs_directory_table *directories,
 uint64_t root_inode,const nus_fs_v3_manifest_entry *entries,size_t entry_count,
 nus_fs_v3_source_open_fn source_open,nus_fs_source_read_at_fn source_read_at,
 nus_fs_v3_source_close_fn source_close,void *source_context,
 uint64_t timestamp_ns,uint32_t owner_id,uint32_t group_id,
 uint64_t last_committed_sequence,
 nus_fs_v3_tree_install_workspace *workspace,
 uint64_t *last_sequence_out,size_t *files_installed_out,
 size_t *directories_installed_out,size_t *failure_index_out,
 nus_fs_stream_stage_result *file_stage_error_out,
 nus_fs_v3_file_publish_result *file_publish_error_out,
 nus_fs_v3_file_publish_result *directory_publish_error_out);
#endif
