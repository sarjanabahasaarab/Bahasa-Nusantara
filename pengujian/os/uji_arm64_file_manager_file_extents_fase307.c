/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-file-extents-v1.h"
#include <assert.h>
#include <string.h>
typedef struct mock{int fail;unsigned calls;nusantara_arm64_fm_file_extent_map_t saved;}mock_t;
static int rd(void*c,uint64_t o,void*p,size_t n){(void)c;(void)o;memset(p,0,n);return 0;}
static int wr(void*c,uint64_t o,const void*p,size_t n){(void)c;(void)o;(void)p;(void)n;return 0;}
static int fl(void*c){(void)c;return 0;}
static int persist(void*c,const nusantara_arm64_fm_file_extent_map_t*m){mock_t*x=c;x->calls++;if(x->fail)return -1;x->saved=*m;return 0;}
int main(void){
 mock_t m;nusantara_arm64_fm_storage_device_t d;nusantara_arm64_fm_block_allocator_t a;
 nusantara_arm64_fm_store_t files;nusantara_arm64_fm_file_extent_map_t map;
 nusantara_arm64_fm_file_extents_t tx;uint8_t bitmap[8];uint64_t b0,b1,b2,b3;
 nusantara_arm64_fm_extent_t e[2],bad[1];
 memset(&m,0,sizeof(m));memset(&map,0,sizeof(map));d.context=&m;d.capacity_bytes=4096;d.read=rd;d.write=wr;d.flush=fl;
 assert(nusantara_arm64_fm_allocator_init_v1(&a,&d,bitmap,8,64,64,4)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_store_init_v1(&files)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&files,"/data.bin",NUSANTARA_ARM64_FM_FILE,192)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_block_alloc_v1(&a,&b0)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_block_alloc_v1(&a,&b1)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_block_alloc_v1(&a,&b2)==NUSANTARA_ARM64_FM_ALLOC_OK);assert(nusantara_arm64_fm_block_alloc_v1(&a,&b3)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_file_extents_init_v1(&tx,&map,&files,&a,persist,&m)==NUSANTARA_ARM64_FM_EXTENT_OK);
 e[0].first_block=b0;e[0].block_count=1;e[1].first_block=b1;e[1].block_count=2;
 assert(nusantara_arm64_fm_file_extent_register_v1(&tx,"/data.bin",e,2)==NUSANTARA_ARM64_FM_EXTENT_OK);
 assert(m.calls==1&&nusantara_arm64_fm_file_extent_find_v1(&tx,"/data.bin")!=0);
 assert(nusantara_arm64_fm_file_extent_register_v1(&tx,"/data.bin",e,2)==NUSANTARA_ARM64_FM_EXTENT_ALREADY_MAPPED);
 assert(nusantara_arm64_fm_add_entry_v1(&files,"/other.bin",NUSANTARA_ARM64_FM_FILE,64)==NUSANTARA_ARM64_FM_OK);
 bad[0].first_block=b1;bad[0].block_count=1;
 assert(nusantara_arm64_fm_file_extent_register_v1(&tx,"/other.bin",bad,1)==NUSANTARA_ARM64_FM_EXTENT_OVERLAP);
 bad[0].first_block=63;bad[0].block_count=1;
 assert(nusantara_arm64_fm_file_extent_register_v1(&tx,"/other.bin",bad,1)==NUSANTARA_ARM64_FM_EXTENT_BLOCK_NOT_ALLOCATED);
 bad[0].first_block=b3;bad[0].block_count=1;m.fail=1;
 assert(nusantara_arm64_fm_file_extent_register_v1(&tx,"/other.bin",bad,1)==NUSANTARA_ARM64_FM_EXTENT_COMMIT_FAILED);
 assert(nusantara_arm64_fm_file_extent_find_v1(&tx,"/other.bin")==0);
 m.fail=0;assert(nusantara_arm64_fm_file_extent_register_v1(&tx,"/other.bin",bad,1)==NUSANTARA_ARM64_FM_EXTENT_OK);
 assert(nusantara_arm64_fm_file_extent_rename_v1(&tx,"/other.bin","/data.bin")==NUSANTARA_ARM64_FM_EXTENT_ALREADY_MAPPED);
 return 0;
}
