/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_BITMAP_PERSISTENCE_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_BITMAP_PERSISTENCE_V1_H
#include <stddef.h>
#include <stdint.h>
#include "file-manager-superblock-v1.h"
typedef enum nusantara_arm64_fm_bitmap_status {
 NUSANTARA_ARM64_FM_BITMAP_OK=0,
 NUSANTARA_ARM64_FM_BITMAP_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_BITMAP_LAYOUT_ERROR,
 NUSANTARA_ARM64_FM_BITMAP_CORRUPT,
 NUSANTARA_ARM64_FM_BITMAP_STORAGE_ERROR
} nusantara_arm64_fm_bitmap_status_t;
nusantara_arm64_fm_bitmap_status_t nusantara_arm64_fm_bitmap_save_v1(
 nusantara_arm64_fm_storage_device_t *,const nusantara_arm64_fm_superblock_t *,
 uint8_t *,size_t,uint8_t *,size_t);
nusantara_arm64_fm_bitmap_status_t nusantara_arm64_fm_bitmap_load_v1(
 const nusantara_arm64_fm_storage_device_t *,const nusantara_arm64_fm_superblock_t *,
 uint8_t *,size_t,uint8_t *,size_t);
#endif
