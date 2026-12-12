/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_DIRECTORY_TX_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_DIRECTORY_TX_V1_H
#include "file-manager-operations-v1.h"
typedef enum nusantara_arm64_fm_dir_tx_status {
 NUSANTARA_ARM64_FM_DIR_TX_OK=0,
 NUSANTARA_ARM64_FM_DIR_TX_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_DIR_TX_NOT_FOUND,
 NUSANTARA_ARM64_FM_DIR_TX_NOT_DIRECTORY,
 NUSANTARA_ARM64_FM_DIR_TX_NOT_EMPTY,
 NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH,
 NUSANTARA_ARM64_FM_DIR_TX_CONFLICT,
 NUSANTARA_ARM64_FM_DIR_TX_NO_SPACE,
 NUSANTARA_ARM64_FM_DIR_TX_COMMIT_FAILED
} nusantara_arm64_fm_dir_tx_status_t;
/* Commit callback must persist the complete candidate store atomically using
 * the metadata redo journal; nonzero means no commit was made. */
typedef int (*nusantara_arm64_fm_dir_commit_fn_v1)(
 void *context,const nusantara_arm64_fm_store_t *candidate);
typedef struct nusantara_arm64_fm_directory_tx {
 nusantara_arm64_fm_store_t *store;
 nusantara_arm64_fm_dir_commit_fn_v1 commit;
 void *context;
} nusantara_arm64_fm_directory_tx_t;
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_tx_init_v1(
 nusantara_arm64_fm_directory_tx_t *,nusantara_arm64_fm_store_t *,
 nusantara_arm64_fm_dir_commit_fn_v1,void *);
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_rename_v1(
 nusantara_arm64_fm_directory_tx_t *,const char *,const char *);
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_move_v1(
 nusantara_arm64_fm_directory_tx_t *,const char *,const char *);
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_delete_empty_v1(
 nusantara_arm64_fm_directory_tx_t *,const char *);
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_delete_recursive_v1(\n nusantara_arm64_fm_directory_tx_t *,const char *);\n#endif