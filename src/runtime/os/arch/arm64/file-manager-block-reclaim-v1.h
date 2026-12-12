/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_BLOCK_RECLAIM_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_BLOCK_RECLAIM_V1_H
#include <stddef.h>
#include <stdint.h>
#include "file-manager-block-allocator-v1.h"
typedef enum nusantara_arm64_fm_reclaim_status { NUSANTARA_ARM64_FM_RECLAIM_OK=0,NUSANTARA_ARM64_FM_RECLAIM_INVALID_ARGUMENT,NUSANTARA_ARM64_FM_RECLAIM_RANGE_ERROR,NUSANTARA_ARM64_FM_RECLAIM_RESERVED_BLOCK,NUSANTARA_ARM64_FM_RECLAIM_ALREADY_FREE,NUSANTARA_ARM64_FM_RECLAIM_DUPLICATE_BLOCK,NUSANTARA_ARM64_FM_RECLAIM_NO_SCRATCH,NUSANTARA_ARM64_FM_RECLAIM_COMMIT_FAILED } nusantara_arm64_fm_reclaim_status_t;
/* Callback atomically persists the candidate bitmap; failure must leave durable state unchanged. */
typedef int (*nusantara_arm64_fm_reclaim_commit_fn_v1)(void *,const uint8_t *,size_t);
/* Explicit block IDs only; caller verifies ownership. Scratch must not alias active bitmap. */
nusantara_arm64_fm_reclaim_status_t nusantara_arm64_fm_reclaim_blocks_v1(nusantara_arm64_fm_block_allocator_t *,const uint64_t *,size_t,uint8_t *,size_t,nusantara_arm64_fm_reclaim_commit_fn_v1,void *);
#endif
