/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_DELETE_RECLAMATION_V1_H
#define NUSANTARA_ARM64_FILE_DELETE_RECLAMATION_V1_H
#include <stddef.h>
#include <stdint.h>
#include "file-manager-file-extents-v1.h"
typedef enum nusantara_arm64_fm_delete_tx_status {
 NUSANTARA_ARM64_FM_DELETE_TX_OK=0,
 NUSANTARA_ARM64_FM_DELETE_TX_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_DELETE_TX_NOT_FOUND,
 NUSANTARA_ARM64_FM_DELETE_TX_NOT_FILE,
 NUSANTARA_ARM64_FM_DELETE_TX_NOT_MAPPED,
 NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP,
 NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_RANGE,
 NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_RESERVED,
 NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_FREE,
 NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_OVERLAP,
 NUSANTARA_ARM64_FM_DELETE_TX_NO_SCRATCH,
 NUSANTARA_ARM64_FM_DELETE_TX_METADATA_ERROR,
 NUSANTARA_ARM64_FM_DELETE_TX_COMMIT_FAILED
} nusantara_arm64_fm_delete_tx_status_t;
typedef struct nusantara_arm64_fm_delete_tx_workspace {
 nusantara_arm64_fm_store_t metadata_candidate;
 nusantara_arm64_fm_file_extent_map_t extent_candidate;
} nusantara_arm64_fm_delete_tx_workspace_t;
/* Persist all three candidates as ONE atomic, crash-safe transaction. */
typedef int (*nusantara_arm64_fm_delete_tx_commit_fn_v1)(
 void *,const nusantara_arm64_fm_store_t *,
 const nusantara_arm64_fm_file_extent_map_t *,const uint8_t *,size_t);
typedef struct nusantara_arm64_fm_delete_tx {
 nusantara_arm64_fm_store_t *metadata;
 nusantara_arm64_fm_file_extent_map_t *extents;
 nusantara_arm64_fm_block_allocator_t *allocator;
 nusantara_arm64_fm_delete_tx_workspace_t *workspace;
 uint8_t *bitmap_scratch;
 size_t bitmap_scratch_bytes;
 nusantara_arm64_fm_delete_tx_commit_fn_v1 commit;
 void *context;
} nusantara_arm64_fm_delete_tx_t;
nusantara_arm64_fm_delete_tx_status_t nusantara_arm64_fm_delete_tx_init_v1(
 nusantara_arm64_fm_delete_tx_t *,nusantara_arm64_fm_store_t *,
 nusantara_arm64_fm_file_extent_map_t *,nusantara_arm64_fm_block_allocator_t *,
 nusantara_arm64_fm_delete_tx_workspace_t *,uint8_t *,size_t,
 nusantara_arm64_fm_delete_tx_commit_fn_v1,void *);
nusantara_arm64_fm_delete_tx_status_t nusantara_arm64_fm_delete_file_reclaim_v1(
 nusantara_arm64_fm_delete_tx_t *,const char *);
#endif
