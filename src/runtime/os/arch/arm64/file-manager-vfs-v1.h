/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_VFS_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_VFS_V1_H
#include <stddef.h>
#include <stdint.h>
#define NUSANTARA_ARM64_VFS_MAX_PATH 192u
typedef enum nusantara_arm64_vfs_kind {
 NUSANTARA_ARM64_VFS_DIRECTORY=1,
 NUSANTARA_ARM64_VFS_FILE=2
} nusantara_arm64_vfs_kind_t;
typedef enum nusantara_arm64_vfs_status {
 NUSANTARA_ARM64_VFS_OK=0,
 NUSANTARA_ARM64_VFS_INVALID_ARGUMENT,
 NUSANTARA_ARM64_VFS_INVALID_PATH,
 NUSANTARA_ARM64_VFS_BUFFER_TOO_SMALL
} nusantara_arm64_vfs_status_t;
typedef struct nusantara_arm64_vfs_entry {
 const char *path; /* Canonical absolute path, e.g. /DOKUMEN/CATATAN.TXT */
 nusantara_arm64_vfs_kind_t kind;
 uint64_t size_bytes; /* Meaningful for files; zero for directories. */
} nusantara_arm64_vfs_entry_t;
typedef struct nusantara_arm64_vfs_item {
 char name[NUSANTARA_ARM64_VFS_MAX_PATH];
 nusantara_arm64_vfs_kind_t kind;
 uint64_t size_bytes;
} nusantara_arm64_vfs_item_t;
/* Lists immediate children from a caller-owned, read-only entry table.
 * This is a bounded VFS adapter, not a disk driver or persistent filesystem. */
nusantara_arm64_vfs_status_t nusantara_arm64_vfs_list_directory_v1(
 const nusantara_arm64_vfs_entry_t *entries,size_t entry_count,
 const char *directory,nusantara_arm64_vfs_item_t *items,
 size_t item_capacity,size_t *out_count);
#endif
