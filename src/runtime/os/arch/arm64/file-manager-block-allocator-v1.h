/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_BLOCK_ALLOCATOR_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_BLOCK_ALLOCATOR_V1_H
#include <stddef.h>
#include <stdint.h>
#include "file-manager-block-storage-v1.h"
typedef enum nusantara_arm64_fm_allocator_status {
 NUSANTARA_ARM64_FM_ALLOC_OK=0,
 NUSANTARA_ARM64_FM_ALLOC_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_ALLOC_NO_SPACE,
 NUSANTARA_ARM64_FM_ALLOC_ALREADY_FREE,
 NUSANTARA_ARM64_FM_ALLOC_RESERVED,
 NUSANTARA_ARM64_FM_ALLOC_OUT_OF_RANGE,
 NUSANTARA_ARM64_FM_ALLOC_STORAGE_ERROR
} nusantara_arm64_fm_allocator_status_t;
typedef struct nusantara_arm64_fm_block_allocator {
 nusantara_arm64_fm_storage_device_t *device;
 uint8_t *bitmap;
 size_t bitmap_bytes;
 uint64_t block_size;
 uint64_t total_blocks;
 uint64_t reserved_blocks;
} nusantara_arm64_fm_block_allocator_t;
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_allocator_init_v1(
 nusantara_arm64_fm_block_allocator_t *,nusantara_arm64_fm_storage_device_t *,
 uint8_t *,size_t,uint64_t,uint64_t,uint64_t);
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_block_alloc_v1(
 nusantara_arm64_fm_block_allocator_t *,uint64_t *);
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_block_free_v1(
 nusantara_arm64_fm_block_allocator_t *,uint64_t);
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_block_read_v1(
 nusantara_arm64_fm_block_allocator_t *,uint64_t,void *);
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_block_write_v1(
 nusantara_arm64_fm_block_allocator_t *,uint64_t,const void *);
#endif
