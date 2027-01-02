#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-fs-superblock-v2.h"
int main(void){
 nus_fs_superblock_v2 s={2u,128u,512u,2u,80u,1u,24u,4096u,1u,1u,2u,4u,6u,1u,0u,0u,0u,0u,0u},d;
 uint8_t b[128];memset(b,0xA5,sizeof b);
 assert(nus_fs_superblock_v2_encode(&s,b,sizeof b)==NUS_FS_SB_V2_OK);
 assert(nus_fs_superblock_v2_decode(b,sizeof b,&d)==NUS_FS_SB_V2_OK);
 assert(d.total_blocks==4096u&&d.bitmap_start==1u&&d.inode_table_start==2u&&d.inode_table_blocks==4u);
 assert(d.directory_table_start==0u&&d.directory_table_blocks==0u);
 {nus_fs_superblock_v2 old=d;b[127]=1u;assert(nus_fs_superblock_v2_decode(b,sizeof b,&d)==NUS_FS_SB_V2_BAD_RESERVED);assert(memcmp(&d,&old,sizeof d)==0);}
 b[127]=0u;s.inode_table_start=1u;assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
 s.inode_table_start=2u;s.data_start=5u;assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
 s.data_start=6u;s.bitmap_blocks=0u;assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
 s.bitmap_blocks=1u;s.feature_flags=1u;assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_UNSUPPORTED_FEATURE);
 s.feature_flags=0u;s.directory_record_version=2u;s.directory_record_bytes=88u;s.directory_table_start=6u;s.directory_table_blocks=2u;s.data_start=8u;
 assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_OK);
 assert(nus_fs_superblock_v2_encode(&s,b,sizeof b)==NUS_FS_SB_V2_OK);assert(nus_fs_superblock_v2_decode(b,sizeof b,&d)==NUS_FS_SB_V2_OK);
 assert(d.directory_record_version==2u&&d.directory_record_bytes==88u&&d.directory_table_start==6u&&d.directory_table_blocks==2u);
 s.directory_table_start=4u;s.directory_table_blocks=2u;assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
 s.directory_table_start=6u;s.directory_table_blocks=0u;assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
 s.directory_table_blocks=2u;s.directory_record_bytes=80u;assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
 assert(nus_fs_superblock_v2_decode(b,127u,&d)==NUS_FS_SB_V2_INVALID);return 0;
}
