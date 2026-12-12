/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_SUPERBLOCK_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_SUPERBLOCK_V1_H
#include <stdint.h>
#include "file-manager-block-storage-v1.h"
#define NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1 64u
#define NUSANTARA_ARM64_FM_SUPERBLOCK_VERSION_V1 1u
typedef enum nusantara_arm64_fm_superblock_status {
 NUSANTARA_ARM64_FM_SB_OK=0,
 NUSANTARA_ARM64_FM_SB_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_SB_INVALID_FORMAT,
 NUSANTARA_ARM64_FM_SB_UNSUPPORTED_VERSION,
 NUSANTARA_ARM64_FM_SB_LAYOUT_ERROR,
 NUSANTARA_ARM64_FM_SB_STORAGE_ERROR
} nusantara_arm64_fm_superblock_status_t;
typedef struct nusantara_arm64_fm_superblock {
 uint32_t block_size;
 uint64_t total_blocks,reserved_blocks,bitmap_start,bitmap_blocks,generation;
} nusantara_arm64_fm_superblock_t;
nusantara_arm64_fm_superblock_status_t nusantara_arm64_fm_superblock_validate_v1(
 const nusantara_arm64_fm_storage_device_t *,const nusantara_arm64_fm_superblock_t *);
nusantara_arm64_fm_superblock_status_t nusantara_arm64_fm_superblock_format_v1(
 nusantara_arm64_fm_storage_device_t *,const nusantara_arm64_fm_superblock_t *);
nusantara_arm64_fm_superblock_status_t nusantara_arm64_fm_superblock_mount_v1(
 const nusantara_arm64_fm_storage_device_t *,nusantara_arm64_fm_superblock_t *);
#endif
