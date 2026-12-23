#ifndef NUSANTARA_COMPONENT_09_PATH_RESOLVE_H
#define NUSANTARA_COMPONENT_09_PATH_RESOLVE_H

#include <stddef.h>
#include <stdint.h>
#include "09-directory-table.h"
#include "09-inode-table.h"

typedef enum {
    NUS_FS_RESOLVE_OK = 0,
    NUS_FS_RESOLVE_INVALID = 1,
    NUS_FS_RESOLVE_NOT_FOUND = 2,
    NUS_FS_RESOLVE_NOT_DIRECTORY = 3,
    NUS_FS_RESOLVE_CORRUPT = 4
} nus_fs_resolve_result;

/* Resolve an absolute path using the mounted in-memory inode and directory
 * indexes. The caller owns all tables and the output is changed only on OK.
 * Symlinks are deliberately not followed in this first version. */
nus_fs_resolve_result nus_fs_resolve_path(
    const char *path, size_t path_length, size_t maximum_path_length,
    uint64_t root_inode, const nus_fs_inode_table *inodes,
    const nus_fs_directory_table *directories, uint64_t *resolved_inode);

#endif
