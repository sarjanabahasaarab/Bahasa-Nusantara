/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_BOOT_RECOVERY_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_BOOT_RECOVERY_V1_H
#include <stddef.h>
#include <stdint.h>
#include "file-manager-delete-journal-v1.h"
#include "file-manager-superblock-v1.h"
typedef enum nusantara_arm64_fm_boot_status {
 NUSANTARA_ARM64_FM_BOOT_OK=0,
 NUSANTARA_ARM64_FM_BOOT_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_BOOT_SUPERBLOCK_ERROR,
 NUSANTARA_ARM64_FM_BOOT_RECOVERY_ERROR,
 NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR,
 NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR,
 NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR
} nusantara_arm64_fm_boot_status_t;
typedef struct nusantara_arm64_fm_boot_state {
 nusantara_arm64_fm_storage_device_t *device;
 nusantara_arm64_fm_delete_journal_v1_t *journal;
 nusantara_arm64_fm_superblock_t superblock;
 nusantara_arm64_fm_block_allocator_t allocator;
 int mounted;
} nusantara_arm64_fm_boot_state_t;
/* Validate recovered metadata, extents and allocation bits before exposing the volume. */
nusantara_arm64_fm_boot_status_t nusantara_arm64_fm_boot_validate_v1(
 const nusantara_arm64_fm_superblock_t *,const nusantara_arm64_fm_store_t *,
 const nusantara_arm64_fm_file_extent_map_t *,const uint8_t *,size_t);
/* Mount order: superblock -> redo journal recovery -> cross-structure validation -> mounted. */
nusantara_arm64_fm_boot_status_t nusantara_arm64_fm_boot_mount_v1(
 nusantara_arm64_fm_boot_state_t *,nusantara_arm64_fm_storage_device_t *,
 nusantara_arm64_fm_delete_journal_v1_t *,nusantara_arm64_fm_store_t *,
 nusantara_arm64_fm_file_extent_map_t *,uint8_t *,size_t);
#endif
