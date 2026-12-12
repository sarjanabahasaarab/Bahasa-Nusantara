/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_BLOCK_STORAGE_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_BLOCK_STORAGE_V1_H
#include <stddef.h>
#include <stdint.h>
typedef int (*nusantara_arm64_fm_storage_read_fn)(void *,uint64_t,void *,size_t);
typedef int (*nusantara_arm64_fm_storage_write_fn)(void *,uint64_t,const void *,size_t);
typedef int (*nusantara_arm64_fm_storage_flush_fn)(void *);
typedef enum nusantara_arm64_fm_storage_status {
 NUSANTARA_ARM64_FM_STORAGE_OK=0,NUSANTARA_ARM64_FM_STORAGE_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_STORAGE_OUT_OF_RANGE,NUSANTARA_ARM64_FM_STORAGE_IO_ERROR
} nusantara_arm64_fm_storage_status_t;
/* Backend-neutral byte-addressed device. Hardware drivers or tests provide callbacks. */
typedef struct nusantara_arm64_fm_storage_device {
 void *context; uint64_t capacity_bytes;
 nusantara_arm64_fm_storage_read_fn read;
 nusantara_arm64_fm_storage_write_fn write;
 nusantara_arm64_fm_storage_flush_fn flush;
} nusantara_arm64_fm_storage_device_t;
nusantara_arm64_fm_storage_status_t nusantara_arm64_fm_storage_validate_v1(const nusantara_arm64_fm_storage_device_t *);
nusantara_arm64_fm_storage_status_t nusantara_arm64_fm_storage_read_v1(const nusantara_arm64_fm_storage_device_t *,uint64_t,void *,size_t);
nusantara_arm64_fm_storage_status_t nusantara_arm64_fm_storage_write_v1(const nusantara_arm64_fm_storage_device_t *,uint64_t,const void *,size_t);
nusantara_arm64_fm_storage_status_t nusantara_arm64_fm_storage_flush_v1(const nusantara_arm64_fm_storage_device_t *);
#endif
