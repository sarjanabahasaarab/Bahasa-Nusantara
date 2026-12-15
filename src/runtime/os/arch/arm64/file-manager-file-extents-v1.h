/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_FILE_EXTENTS_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_FILE_EXTENTS_V1_H
#include <stddef.h>
#include <stdint.h>
#include "file-manager-block-allocator-v1.h"
#include "file-manager-operations-v1.h"
#define NUSANTARA_ARM64_FM_EXTENT_MAX 16u
typedef struct nusantara_arm64_fm_extent {uint64_t first_block;uint64_t block_count;} nusantara_arm64_fm_extent_t;
typedef struct nusantara_arm64_fm_file_extent_entry {
 char path[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 size_t extent_count;
 nusantara_arm64_fm_extent_t extents[NUSANTARA_ARM64_FM_EXTENT_MAX];
} nusantara_arm64_fm_file_extent_entry_t;
typedef struct nusantara_arm64_fm_file_extent_map {
 nusantara_arm64_fm_file_extent_entry_t entries[NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX];
 size_t count;
} nusantara_arm64_fm_file_extent_map_t;
typedef enum nusantara_arm64_fm_extent_status {
 NUSANTARA_ARM64_FM_EXTENT_OK=0,
 NUSANTARA_ARM64_FM_EXTENT_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_EXTENT_FILE_NOT_FOUND,
 NUSANTARA_ARM64_FM_EXTENT_NOT_FILE,
 NUSANTARA_ARM64_FM_EXTENT_ALREADY_MAPPED,
 NUSANTARA_ARM64_FM_EXTENT_NO_SPACE,
 NUSANTARA_ARM64_FM_EXTENT_RANGE_ERROR,
 NUSANTARA_ARM64_FM_EXTENT_BLOCK_NOT_ALLOCATED,
 NUSANTARA_ARM64_FM_EXTENT_OVERLAP,
 NUSANTARA_ARM64_FM_EXTENT_SIZE_MISMATCH,
 NUSANTARA_ARM64_FM_EXTENT_COMMIT_FAILED
} nusantara_arm64_fm_extent_status_t;
/* Callback must durably persist the complete candidate map atomically. */
typedef int (*nusantara_arm64_fm_extent_commit_fn_v1)(void *,const nusantara_arm64_fm_file_extent_map_t *);
typedef struct nusantara_arm64_fm_file_extents {
 nusantara_arm64_fm_file_extent_map_t *map;
 const nusantara_arm64_fm_store_t *metadata;
 const nusantara_arm64_fm_block_allocator_t *allocator;
 nusantara_arm64_fm_extent_commit_fn_v1 commit;
 void *context;
} nusantara_arm64_fm_file_extents_t;
nusantara_arm64_fm_extent_status_t nusantara_arm64_fm_file_extents_init_v1(
 nusantara_arm64_fm_file_extents_t *,nusantara_arm64_fm_file_extent_map_t *,
 const nusantara_arm64_fm_store_t *,const nusantara_arm64_fm_block_allocator_t *,
 nusantara_arm64_fm_extent_commit_fn_v1,void *);
nusantara_arm64_fm_extent_status_t nusantara_arm64_fm_file_extent_register_v1(
 nusantara_arm64_fm_file_extents_t *,const char *,
 const nusantara_arm64_fm_extent_t *,size_t);
nusantara_arm64_fm_extent_status_t nusantara_arm64_fm_file_extent_rename_v1(
 nusantara_arm64_fm_file_extents_t *,const char *,const char *);
const nusantara_arm64_fm_file_extent_entry_t *nusantara_arm64_fm_file_extent_find_v1(
 const nusantara_arm64_fm_file_extents_t *,const char *);
#endif
