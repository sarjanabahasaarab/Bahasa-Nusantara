#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-inode-v2-table-io.h"
#include "09-directory-record-v2.h"

int main(void) {
 nus_fs_inode_v2_slot slots[6]; memset(slots,0,sizeof slots);
 slots[0].occupied=1;
 slots[0].inode.metadata=(nus_fs_metadata){1u,0u,1u,1u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY};
 slots[1].occupied=1;
 slots[1].inode.metadata=(nus_fs_metadata){2u,4u,1u,1u,1000u,1000u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
 slots[1].inode.extent_map_lba=12u;slots[1].inode.extent_map_blocks=1u;
 nus_fs_inode_v2_table inodes={slots,6u,2u};
 uint8_t inode_image[512];memset(inode_image,0xA5,sizeof inode_image);
 assert(nus_fs_inode_v2_table_encode(&inodes,1u,512u,1u,inode_image,sizeof inode_image)==NUS_FS_INODE_V2_IO_OK);
 nus_fs_inode_v2 decoded;
 assert(nus_fs_inode_v2_decode(inode_image,80u,&decoded)==NUS_FS_INODE_V2_OK);
 assert(decoded.metadata.inode_number==1u&&decoded.metadata.type==NUS_FS_NODE_DIRECTORY);
 assert(nus_fs_inode_v2_decode(inode_image+80u,80u,&decoded)==NUS_FS_INODE_V2_OK);
 assert(decoded.metadata.inode_number==2u&&decoded.extent_map_lba==12u);
 for(size_t i=160u;i<sizeof inode_image;i++)assert(inode_image[i]==0u);
 assert(nus_fs_inode_v2_table_encode(&inodes,1u,512u,1u,(uint8_t*)slots,sizeof inode_image)==NUS_FS_INODE_V2_IO_INVALID);
 {
  nus_fs_inode_v2_slot saved=slots[2];
  slots[2]=slots[1];inodes.count=3u;
  assert(nus_fs_inode_v2_table_encode(&inodes,1u,512u,1u,inode_image,sizeof inode_image)==NUS_FS_INODE_V2_IO_DUPLICATE);
  slots[2]=saved;inodes.count=2u;
  assert(nus_fs_inode_v2_table_encode(&inodes,1u,512u,99u,inode_image,sizeof inode_image)==NUS_FS_INODE_V2_IO_ROOT_MISSING);
 }

 nus_fs_directory_entry entries[4],candidate_entries[4];
 nus_fs_directory_table dirs={0},loaded={0};
 assert(nus_fs_directory_table_init(&dirs,entries,4u)==NUS_FS_DIR_OK);
 assert(nus_fs_directory_insert(&dirs,1u,2u,"kernel.bin",10u)==NUS_FS_DIR_OK);
 uint8_t directory_image[88u*4u];memset(directory_image,0xA5,sizeof directory_image);
 assert(nus_fs_directory_record_v2_encode(&inodes,&dirs,directory_image,sizeof directory_image)==NUS_FS_DIR_RECORD_OK);
 assert(directory_image[0]==1u&&directory_image[8]==2u&&directory_image[16]==10u);
 assert(nus_fs_directory_table_init(&loaded,candidate_entries,4u)==NUS_FS_DIR_OK);
 nus_fs_directory_entry decode_candidates[4];
 assert(nus_fs_directory_record_v2_load(directory_image,sizeof directory_image,&inodes,&loaded,decode_candidates,4u)==NUS_FS_DIR_RECORD_OK);
 assert(loaded.count==1u);
 const nus_fs_directory_entry *found=nus_fs_directory_find(&loaded,1u,"kernel.bin",10u);
 assert(found&&found->child_inode==2u);
 assert(nus_fs_directory_record_v2_encode(&inodes,&dirs,(uint8_t*)entries,sizeof directory_image)==NUS_FS_DIR_RECORD_INVALID);
 {
  nus_fs_directory_entry duplicate_entries[4];memcpy(duplicate_entries,entries,sizeof entries);
  duplicate_entries[1]=duplicate_entries[0];
  nus_fs_directory_table duplicate={duplicate_entries,4u,2u};
  assert(nus_fs_directory_record_v2_encode(&inodes,&duplicate,directory_image,sizeof directory_image)==NUS_FS_DIR_RECORD_DUPLICATE);
 }
 {
  nus_fs_directory_entry bad_entries[4];memcpy(bad_entries,entries,sizeof entries);
  bad_entries[0].child_inode=99u;
  nus_fs_directory_table bad={bad_entries,4u,1u};
  assert(nus_fs_directory_record_v2_encode(&inodes,&bad,directory_image,sizeof directory_image)==NUS_FS_DIR_RECORD_INODE_MISSING);
 }
 return 0;
}
