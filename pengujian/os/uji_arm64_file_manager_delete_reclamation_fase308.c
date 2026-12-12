/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-delete-reclamation-v1.h"
#include <assert.h>
#include <string.h>
typedef struct mock {
 int fail;unsigned calls;
 nusantara_arm64_fm_store_t metadata;
 nusantara_arm64_fm_file_extent_map_t extents;
 uint8_t bitmap[8];size_t bitmap_bytes;
} mock_t;
static int rd(void*c,uint64_t o,void*p,size_t n){(void)c;(void)o;memset(p,0,n);return 0;}
static int wr(void*c,uint64_t o,const void*p,size_t n){(void)c;(void)o;(void)p;(void)n;return 0;}
static int fl(void*c){(void)c;return 0;}
static int commit(void*c,const nusantara_arm64_fm_store_t*m,const nusantara_arm64_fm_file_extent_map_t*e,const uint8_t*b,size_t n){
 mock_t*x=c;x->calls++;if(x->fail)return -1;x->metadata=*m;x->extents=*e;memcpy(x->bitmap,b,n);x->bitmap_bytes=n;return 0;
}
static void setup(mock_t*m,nusantara_arm64_fm_store_t*files,nusantara_arm64_fm_file_extent_map_t*map,
 nusantara_arm64_fm_block_allocator_t*a,nusantara_arm64_fm_storage_device_t*d,uint8_t*bitmap,
 uint64_t*first,uint64_t*second){
 memset(m,0,sizeof(*m));memset(map,0,sizeof(*map));d->context=m;d->capacity_bytes=4096;d->read=rd;d->write=wr;d->flush=fl;
 assert(nusantara_arm64_fm_allocator_init_v1(a,d,bitmap,8,64,64,4)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_store_init_v1(files)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(files,"/erase.bin",NUSANTARA_ARM64_FM_FILE,128)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_block_alloc_v1(a,first)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_block_alloc_v1(a,second)==NUSANTARA_ARM64_FM_ALLOC_OK);
 strcpy(map->entries[0].path,"/erase.bin");map->entries[0].extent_count=2;
 map->entries[0].extents[0].first_block=*first;map->entries[0].extents[0].block_count=1;
 map->entries[0].extents[1].first_block=*second;map->entries[0].extents[1].block_count=1;map->count=1;
}
int main(void){
 mock_t m;nusantara_arm64_fm_store_t files;nusantara_arm64_fm_file_extent_map_t map;
 nusantara_arm64_fm_block_allocator_t a;nusantara_arm64_fm_storage_device_t d;
 nusantara_arm64_fm_delete_tx_workspace_t w;nusantara_arm64_fm_delete_tx_t tx;
 uint8_t bitmap[8],scratch[8];uint64_t x,y;unsigned bitx,bity;
 setup(&m,&files,&map,&a,&d,bitmap,&x,&y);bitx=(unsigned)(1u<<(x%8u));bity=(unsigned)(1u<<(y%8u));
 assert(nusantara_arm64_fm_delete_tx_init_v1(&tx,&files,&map,&a,&w,scratch,8,commit,&m)==NUSANTARA_ARM64_FM_DELETE_TX_OK);
 m.fail=1;assert(nusantara_arm64_fm_delete_file_reclaim_v1(&tx,"/erase.bin")==NUSANTARA_ARM64_FM_DELETE_TX_COMMIT_FAILED);
 assert(files.count==2&&map.count==1&&(bitmap[x/8]&bitx)&&(bitmap[y/8]&bity));
 m.fail=0;assert(nusantara_arm64_fm_delete_file_reclaim_v1(&tx,"/erase.bin")==NUSANTARA_ARM64_FM_DELETE_TX_OK);
 assert(files.count==1&&map.count==0&&!(bitmap[x/8]&bitx)&&!(bitmap[y/8]&bity));
 assert(m.calls==2&&m.metadata.count==1&&m.extents.count==0&&m.bitmap_bytes==8);
 assert(nusantara_arm64_fm_delete_file_reclaim_v1(&tx,"/erase.bin")==NUSANTARA_ARM64_FM_DELETE_TX_NOT_FOUND);
 setup(&m,&files,&map,&a,&d,bitmap,&x,&y);
 assert(nusantara_arm64_fm_delete_tx_init_v1(&tx,&files,&map,&a,&w,scratch,8,commit,&m)==NUSANTARA_ARM64_FM_DELETE_TX_OK);
 map.entries[0].extents[1].first_block=x;
 assert(nusantara_arm64_fm_delete_file_reclaim_v1(&tx,"/erase.bin")==NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_OVERLAP);
 return 0;
}
