/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_DELETE_JOURNAL_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_DELETE_JOURNAL_V1_H
#include "file-manager-delete-reclamation-v1.h"
#include "file-manager-journal-v1.h"
typedef struct nusantara_arm64_fm_delete_journal_v1 {
 nusantara_arm64_fm_storage_device_t *device;
 uint64_t journal_offset,journal_capacity,state_offset,sequence;
 uint8_t *payload,*journal_scratch;
 size_t payload_capacity,journal_scratch_capacity,bitmap_bytes;
} nusantara_arm64_fm_delete_journal_v1_t;
nusantara_arm64_fm_delete_tx_status_t nusantara_arm64_fm_delete_journal_init_v1(
 nusantara_arm64_fm_delete_journal_v1_t *,nusantara_arm64_fm_storage_device_t *,
 uint64_t,uint64_t,uint64_t,uint64_t,uint8_t *,size_t,uint8_t *,size_t,size_t);
int nusantara_arm64_fm_delete_journal_commit_v1(void *,
 const nusantara_arm64_fm_store_t *,const nusantara_arm64_fm_file_extent_map_t *,
 const uint8_t *,size_t);
nusantara_arm64_fm_delete_tx_status_t nusantara_arm64_fm_delete_journal_recover_v1(
 nusantara_arm64_fm_delete_journal_v1_t *,nusantara_arm64_fm_store_t *,
 nusantara_arm64_fm_file_extent_map_t *,uint8_t *,size_t);
#endif
