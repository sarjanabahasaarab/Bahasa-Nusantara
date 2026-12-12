/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-block-storage-v1.h"
nusantara_arm64_fm_storage_status_t nusantara_arm64_fm_storage_validate_v1(const nusantara_arm64_fm_storage_device_t *d) {
 if(!d||!d->context||d->capacity_bytes==0u||!d->read||!d->write||!d->flush)return NUSANTARA_ARM64_FM_STORAGE_INVALID_ARGUMENT;
 return NUSANTARA_ARM64_FM_STORAGE_OK;
}
static nusantara_arm64_fm_storage_status_t range_check(const nusantara_arm64_fm_storage_device_t *d,uint64_t off,const void *buf,size_t n) {
 nusantara_arm64_fm_storage_status_t st=nusantara_arm64_fm_storage_validate_v1(d);
 if(st!=NUSANTARA_ARM64_FM_STORAGE_OK)return st;
 if(n!=0u&&!buf)return NUSANTARA_ARM64_FM_STORAGE_INVALID_ARGUMENT;
 if(off>d->capacity_bytes||(uint64_t)n>d->capacity_bytes-off)return NUSANTARA_ARM64_FM_STORAGE_OUT_OF_RANGE;
 return NUSANTARA_ARM64_FM_STORAGE_OK;
}
nusantara_arm64_fm_storage_status_t nusantara_arm64_fm_storage_read_v1(const nusantara_arm64_fm_storage_device_t *d,uint64_t off,void *buf,size_t n) {
 nusantara_arm64_fm_storage_status_t st=range_check(d,off,buf,n);
 if(st!=NUSANTARA_ARM64_FM_STORAGE_OK||n==0u)return st;
 return d->read(d->context,off,buf,n)==0?NUSANTARA_ARM64_FM_STORAGE_OK:NUSANTARA_ARM64_FM_STORAGE_IO_ERROR;
}
nusantara_arm64_fm_storage_status_t nusantara_arm64_fm_storage_write_v1(const nusantara_arm64_fm_storage_device_t *d,uint64_t off,const void *buf,size_t n) {
 nusantara_arm64_fm_storage_status_t st=range_check(d,off,buf,n);
 if(st!=NUSANTARA_ARM64_FM_STORAGE_OK||n==0u)return st;
 return d->write(d->context,off,buf,n)==0?NUSANTARA_ARM64_FM_STORAGE_OK:NUSANTARA_ARM64_FM_STORAGE_IO_ERROR;
}
nusantara_arm64_fm_storage_status_t nusantara_arm64_fm_storage_flush_v1(const nusantara_arm64_fm_storage_device_t *d) {
 nusantara_arm64_fm_storage_status_t st=nusantara_arm64_fm_storage_validate_v1(d);
 if(st!=NUSANTARA_ARM64_FM_STORAGE_OK)return st;
 return d->flush(d->context)==0?NUSANTARA_ARM64_FM_STORAGE_OK:NUSANTARA_ARM64_FM_STORAGE_IO_ERROR;
}
