/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-block-storage-v1.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
typedef struct memory_device { unsigned char bytes[64]; int fail_read,fail_write,fail_flush; unsigned flushes; } memory_device_t;
static int mem_read(void *ctx,uint64_t off,void *out,size_t n) { memory_device_t *m=ctx; if(m->fail_read)return -1; memcpy(out,m->bytes+(size_t)off,n);return 0; }
static int mem_write(void *ctx,uint64_t off,const void *in,size_t n) { memory_device_t *m=ctx; if(m->fail_write)return -1; memcpy(m->bytes+(size_t)off,in,n);return 0; }
static int mem_flush(void *ctx) { memory_device_t *m=ctx; if(m->fail_flush)return -1; ++m->flushes;return 0; }
int main(void) {
 memory_device_t mem={{0},0,0,0,0}; nusantara_arm64_fm_storage_device_t d={&mem,64u,mem_read,mem_write,mem_flush};
 const char payload[]="NUSANTARA"; char output[sizeof(payload)];
 assert(nusantara_arm64_fm_storage_validate_v1(&d)==NUSANTARA_ARM64_FM_STORAGE_OK);
 assert(nusantara_arm64_fm_storage_write_v1(&d,7u,payload,sizeof(payload))==NUSANTARA_ARM64_FM_STORAGE_OK);
 assert(nusantara_arm64_fm_storage_read_v1(&d,7u,output,sizeof(output))==NUSANTARA_ARM64_FM_STORAGE_OK);
 assert(memcmp(payload,output,sizeof(payload))==0);
 assert(nusantara_arm64_fm_storage_read_v1(&d,64u,0,0u)==NUSANTARA_ARM64_FM_STORAGE_OK);
 assert(nusantara_arm64_fm_storage_write_v1(&d,64u,0,0u)==NUSANTARA_ARM64_FM_STORAGE_OK);
 assert(nusantara_arm64_fm_storage_read_v1(&d,63u,output,2u)==NUSANTARA_ARM64_FM_STORAGE_OUT_OF_RANGE);
 assert(nusantara_arm64_fm_storage_write_v1(&d,UINT64_MAX,payload,1u)==NUSANTARA_ARM64_FM_STORAGE_OUT_OF_RANGE);
 assert(nusantara_arm64_fm_storage_read_v1(&d,0u,0,1u)==NUSANTARA_ARM64_FM_STORAGE_INVALID_ARGUMENT);
 mem.fail_read=1; assert(nusantara_arm64_fm_storage_read_v1(&d,0u,output,1u)==NUSANTARA_ARM64_FM_STORAGE_IO_ERROR);
 mem.fail_read=0;mem.fail_write=1; assert(nusantara_arm64_fm_storage_write_v1(&d,0u,payload,1u)==NUSANTARA_ARM64_FM_STORAGE_IO_ERROR);
 mem.fail_write=0; assert(nusantara_arm64_fm_storage_flush_v1(&d)==NUSANTARA_ARM64_FM_STORAGE_OK&&mem.flushes==1u);
 mem.fail_flush=1; assert(nusantara_arm64_fm_storage_flush_v1(&d)==NUSANTARA_ARM64_FM_STORAGE_IO_ERROR);
 d.context=0; assert(nusantara_arm64_fm_storage_validate_v1(&d)==NUSANTARA_ARM64_FM_STORAGE_INVALID_ARGUMENT);
 return 0;
}
