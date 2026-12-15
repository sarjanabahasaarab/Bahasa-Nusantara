/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-superblock-v1.h"
#include <assert.h>
#include <string.h>
typedef struct memdev { uint8_t bytes[4096];int fail_read,fail_write,fail_flush;unsigned flushes; } memdev_t;
static int rd(void *c,uint64_t o,void *p,size_t n){memdev_t *m=c;if(m->fail_read)return -1;memcpy(p,m->bytes+(size_t)o,n);return 0;}
static int wr(void *c,uint64_t o,const void *p,size_t n){memdev_t *m=c;if(m->fail_write)return -1;memcpy(m->bytes+(size_t)o,p,n);return 0;}
static int fl(void *c){memdev_t *m=c;if(m->fail_flush)return -1;++m->flushes;return 0;}
int main(void){
 memdev_t m={{0},0,0,0,0};nusantara_arm64_fm_storage_device_t d={&m,sizeof(m.bytes),rd,wr,fl};
 nusantara_arm64_fm_superblock_t in={128u,32u,2u,2u,1u,7u},out={0};
 assert(nusantara_arm64_fm_superblock_validate_v1(&d,&in)==NUSANTARA_ARM64_FM_SB_OK);
 assert(nusantara_arm64_fm_superblock_format_v1(&d,&in)==NUSANTARA_ARM64_FM_SB_OK);
 assert(m.flushes==1u);
 assert(nusantara_arm64_fm_superblock_mount_v1(&d,&out)==NUSANTARA_ARM64_FM_SB_OK);
 assert(out.block_size==128u&&out.total_blocks==32u&&out.reserved_blocks==2u&&out.bitmap_start==2u&&out.bitmap_blocks==1u&&out.generation==7u);
 m.bytes[24]^=1u;
 assert(nusantara_arm64_fm_superblock_mount_v1(&d,&out)==NUSANTARA_ARM64_FM_SB_INVALID_FORMAT);
 m.bytes[24]^=1u;
 in.bitmap_start=1u;
 assert(nusantara_arm64_fm_superblock_format_v1(&d,&in)==NUSANTARA_ARM64_FM_SB_LAYOUT_ERROR);
 in.bitmap_start=2u;m.fail_write=1;
 assert(nusantara_arm64_fm_superblock_format_v1(&d,&in)==NUSANTARA_ARM64_FM_SB_STORAGE_ERROR);
 m.fail_write=0;m.fail_read=1;
 assert(nusantara_arm64_fm_superblock_mount_v1(&d,&out)==NUSANTARA_ARM64_FM_SB_STORAGE_ERROR);
 m.fail_read=0;m.fail_flush=1;
 assert(nusantara_arm64_fm_superblock_format_v1(&d,&in)==NUSANTARA_ARM64_FM_SB_STORAGE_ERROR);
 return 0;
}
