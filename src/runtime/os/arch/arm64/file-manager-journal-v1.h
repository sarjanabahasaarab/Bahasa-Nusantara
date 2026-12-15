/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_JOURNAL_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_JOURNAL_V1_H
#include <stddef.h>
#include <stdint.h>
#include "file-manager-block-storage-v1.h"
#define NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1 40u
typedef enum nusantara_arm64_fm_journal_status {
 NUSANTARA_ARM64_FM_JOURNAL_OK=0,
 NUSANTARA_ARM64_FM_JOURNAL_NO_PENDING,
 NUSANTARA_ARM64_FM_JOURNAL_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_JOURNAL_RANGE_ERROR,
 NUSANTARA_ARM64_FM_JOURNAL_CORRUPT,
 NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR
} nusantara_arm64_fm_journal_status_t;
nusantara_arm64_fm_journal_status_t nusantara_arm64_fm_journal_commit_v1(
 nusantara_arm64_fm_storage_device_t *,uint64_t,uint64_t,uint64_t,
 const void *,size_t,uint8_t *,size_t);
nusantara_arm64_fm_journal_status_t nusantara_arm64_fm_journal_recover_v1(
 nusantara_arm64_fm_storage_device_t *,uint64_t,uint64_t,uint8_t *,size_t);
#endif
