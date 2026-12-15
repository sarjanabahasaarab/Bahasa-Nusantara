/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_METADATA_TX_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_METADATA_TX_V1_H
#include "file-manager-operations-v1.h"
#include "file-manager-journal-v1.h"
typedef enum nusantara_arm64_fm_metadata_tx_status {
 NUSANTARA_ARM64_FM_META_TX_OK=0,
 NUSANTARA_ARM64_FM_META_TX_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_META_TX_RANGE_ERROR,
 NUSANTARA_ARM64_FM_META_TX_CORRUPT,
 NUSANTARA_ARM64_FM_META_TX_STORAGE_ERROR,
 NUSANTARA_ARM64_FM_META_TX_JOURNAL_ERROR,
 NUSANTARA_ARM64_FM_META_TX_OPERATION_ERROR
} nusantara_arm64_fm_metadata_tx_status_t;
typedef struct nusantara_arm64_fm_metadata_tx {
 nusantara_arm64_fm_store_t *store;
 nusantara_arm64_fm_storage_device_t *device;
 uint64_t metadata_offset,journal_offset,journal_capacity,sequence;
 uint8_t *payload,*scratch;
 size_t payload_capacity,scratch_capacity;
} nusantara_arm64_fm_metadata_tx_t;
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_init_v1(
 nusantara_arm64_fm_metadata_tx_t *,nusantara_arm64_fm_store_t *,
 nusantara_arm64_fm_storage_device_t *,uint64_t,uint64_t,uint64_t,uint64_t,
 uint8_t *,size_t,uint8_t *,size_t);
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_recover_v1(
 nusantara_arm64_fm_metadata_tx_t *);
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_add_v1(
 nusantara_arm64_fm_metadata_tx_t *,const char *,nusantara_arm64_fm_kind_t,uint64_t);
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_copy_v1(
 nusantara_arm64_fm_metadata_tx_t *,const char *,const char *);
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_move_v1(
 nusantara_arm64_fm_metadata_tx_t *,const char *,const char *);
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_rename_v1(
 nusantara_arm64_fm_metadata_tx_t *,const char *,const char *);
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_delete_v1(
 nusantara_arm64_fm_metadata_tx_t *,const char *);
#endif