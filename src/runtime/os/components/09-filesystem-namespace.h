#ifndef NUSANTARA_COMPONENT_09_FILESYSTEM_NAMESPACE_H
#define NUSANTARA_COMPONENT_09_FILESYSTEM_NAMESPACE_H

#include "09-directory-table.h"
#include "09-inode-table.h"

typedef enum {
    NUS_FS_NAMESPACE_OK = 0,
    NUS_FS_NAMESPACE_INVALID = 1,
    NUS_FS_NAMESPACE_EXISTS = 2,
    NUS_FS_NAMESPACE_NOT_FOUND = 3,
    NUS_FS_NAMESPACE_NOT_DIRECTORY = 4,
    NUS_FS_NAMESPACE_NOT_EMPTY = 5,
    NUS_FS_NAMESPACE_PROTECTED = 6,
    NUS_FS_NAMESPACE_FULL = 7,
    NUS_FS_NAMESPACE_CORRUPT = 8
} nus_fs_namespace_result;

/* In-memory namespace mutation. Caller supplies the new inode identity and
 * owns both fixed-capacity tables. This API does not allocate data blocks or
 * persist changes to the block device. */
nus_fs_namespace_result nus_fs_namespace_create(
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    uint64_t parent_inode, const nus_fs_metadata *new_metadata,
    const char *name, size_t name_length);

/* Remove a non-root file/symlink, or an empty directory. No recursive delete. */
nus_fs_namespace_result nus_fs_namespace_unlink(
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    uint64_t parent_inode, const char *name, size_t name_length);

/* Rename within one parent directory. Does not move entries or persist changes. */
nus_fs_namespace_result nus_fs_namespace_rename(
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    uint64_t parent_inode, const char *old_name, size_t old_length,
    const char *new_name, size_t new_length);

#endif
