/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-delete-journal-v1.h"
#include <assert.h>
#include <string.h>
typedef struct memdisk { uint8_t bytes[220000]; int fail_state_once; } memdisk_t;
static int read_disk(void*c,uint64_t o,void*p,size_t n){memdisk_t*d=c;if(o>sizeof(d->bytes)||n>sizeof(d->bytes)-(size_t)o)return -1;memcpy(p,d->bytes+(size_t)o,n);return 0;}
static int write_disk(void*c,uint64_t o,const void*p,size_t n){memdisk_t*d=c;if(d->fail_state_once&&o==100000u){d->fail_state_once=0;return -1;}if(o>sizeof(d->bytes)||n>sizeof(d->bytes)-(size_t)o)return -1;memcpy(d->bytes+(size_t)o,p,n);return 0;}
static int flush_disk(void*c){(void)c;return 0;}
static memdisk_t disk;
static uint8_t bitmap[32],bitmap_scratch[32],payload[90000],journal_scratch[90000];
int main(void){
 nusantara_arm64_fm_storage_device_t dev;
 nusantara_arm64_fm_block_allocator_t allocator;
 nusantara_arm64_fm_store_t metadata,recovered_metadata;
 nusantara_arm64_fm_file_extent_map_t extents,recovered_extents;
 nusantara_arm64_fm_delete_journal_v1_t journal;
 nusantara_arm64_fm_delete_tx_workspace_t workspace;
 nusantara_arm64_fm_delete_tx_t tx;
 uint64_t block;
 memset(&disk,0,sizeof(disk));memset(bitmap,0,sizeof(bitmap));
 dev.context=&disk;dev.capacity_bytes=sizeof(disk.bytes);dev.read=read_disk;dev.write=write_disk;dev.flush=flush_disk;
 assert(nusantara_arm64_fm_allocator_init_v1(&allocator,&dev,bitmap,sizeof(bitmap),64,256,4)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_store_init_v1(&metadata)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&metadata,"/hapus.bin",NUSANTARA_ARM64_FM_FILE,64)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_block_alloc_v1(&allocator,&block)==NUSANTARA_ARM64_FM_ALLOC_OK);
 memset(&extents,0,sizeof(extents));strcpy(extents.entries[0].path,"/hapus.bin");
 extents.entries[0].extent_count=1;extents.entries[0].extents[0].first_block=block;
 extents.entries[0].extents[0].block_count=1;extents.count=1;
 assert(nusantara_arm64_fm_delete_journal_init_v1(&journal,&dev,0,90000,100000,0,
   payload,sizeof(payload),journal_scratch,sizeof(journal_scratch),sizeof(bitmap))==NUSANTARA_ARM64_FM_DELETE_TX_OK);
 assert(nusantara_arm64_fm_delete_journal_commit_v1(&journal,&metadata,&extents,bitmap,sizeof(bitmap))==0);
 assert(nusantara_arm64_fm_delete_tx_init_v1(&tx,&metadata,&extents,&allocator,&workspace,
   bitmap_scratch,sizeof(bitmap_scratch),nusantara_arm64_fm_delete_journal_commit_v1,&journal)==NUSANTARA_ARM64_FM_DELETE_TX_OK);
 disk.fail_state_once=1;
 assert(nusantara_arm64_fm_delete_file_reclaim_v1(&tx,"/hapus.bin")==NUSANTARA_ARM64_FM_DELETE_TX_COMMIT_FAILED);
 assert(metadata.count==2&&extents.count==1&&(bitmap[block/8]&(uint8_t)(1u<<(block%8)))!=0);
 memset(&recovered_metadata,0,sizeof(recovered_metadata));memset(&recovered_extents,0,sizeof(recovered_extents));
 memset(bitmap_scratch,0,sizeof(bitmap_scratch));
 assert(nusantara_arm64_fm_delete_journal_recover_v1(&journal,&recovered_metadata,&recovered_extents,bitmap_scratch,sizeof(bitmap_scratch))==NUSANTARA_ARM64_FM_DELETE_TX_OK);
 assert(recovered_metadata.count==1&&recovered_extents.count==0);
 assert((bitmap_scratch[block/8]&(uint8_t)(1u<<(block%8)))==0);
 assert(strcmp(recovered_metadata.entries[0].path,"/")==0);
 assert(nusantara_arm64_fm_delete_file_reclaim_v1(&tx,"/hapus.bin")==NUSANTARA_ARM64_FM_DELETE_TX_OK);
 assert(metadata.count==1&&extents.count==0&&(bitmap[block/8]&(uint8_t)(1u<<(block%8)))==0);
 return 0;
}
