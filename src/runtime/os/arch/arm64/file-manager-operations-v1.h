/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_OPERATIONS_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_OPERATIONS_V1_H
#include <stddef.h>
#include <stdint.h>
#define NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX 128u
#define NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX 192u
typedef enum nusantara_arm64_fm_kind {
 NUSANTARA_ARM64_FM_DIRECTORY=1,
 NUSANTARA_ARM64_FM_FILE=2
} nusantara_arm64_fm_kind_t;
typedef enum nusantara_arm64_fm_status {
 NUSANTARA_ARM64_FM_OK=0,
 NUSANTARA_ARM64_FM_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_INVALID_PATH,
 NUSANTARA_ARM64_FM_NOT_FOUND,
 NUSANTARA_ARM64_FM_NOT_FILE,
 NUSANTARA_ARM64_FM_NOT_EMPTY,
 NUSANTARA_ARM64_FM_ALREADY_EXISTS,
 NUSANTARA_ARM64_FM_NO_SPACE
} nusantara_arm64_fm_status_t;
/* Mutable in-memory metadata store. Path storage is owned by each entry. */
typedef struct nusantara_arm64_fm_entry {
 char path[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 nusantara_arm64_fm_kind_t kind;
 uint64_t size_bytes;
} nusantara_arm64_fm_entry_t;
typedef struct nusantara_arm64_fm_store {
 nusantara_arm64_fm_entry_t entries[NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX];
 size_t count;
} nusantara_arm64_fm_store_t;
nusantara_arm64_fm_status_t nusantara_arm64_fm_store_init_v1(
 nusantara_arm64_fm_store_t *store);
nusantara_arm64_fm_status_t nusantara_arm64_fm_add_entry_v1(\n nusantara_arm64_fm_store_t *store,const char *path,\n nusantara_arm64_fm_kind_t kind,uint64_t size_bytes);\nnusantara_arm64_fm_status_t nusantara_arm64_fm_copy_file_v1(
 nusantara_arm64_fm_store_t *store,const char *source,const char *destination);
nusantara_arm64_fm_status_t nusantara_arm64_fm_move_file_v1(
 nusantara_arm64_fm_store_t *store,const char *source,const char *destination);
nusantara_arm64_fm_status_t nusantara_arm64_fm_rename_file_v1(
 nusantara_arm64_fm_store_t *store,const char *source,const char *new_name);
nusantara_arm64_fm_status_t nusantara_arm64_fm_delete_file_v1(
 nusantara_arm64_fm_store_t *store,const char *path);
#endif
