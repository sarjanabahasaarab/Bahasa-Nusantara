#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-superblock-v3.h"
int main(void){
 nus_fs_v3_format_layout source,decoded,before;uint8_t bytes[NUS_FS_SUPERBLOCK_V3_BYTES];
 assert(nus_fs_v3_format_plan_create(4096u,512u,8u,12u,1u,&source)==NUS_FS_V3_PLAN_OK);
 memset(&decoded,0xA5,sizeof decoded);before=decoded;
 assert(nus_fs_superblock_v3_encode(&source,bytes,sizeof bytes)==NUS_FS_SB_V3_OK);
 assert(memcmp(bytes,"NUSFS003",8u)==0);
 assert(nus_fs_superblock_v3_decode(bytes,sizeof bytes,&decoded)==NUS_FS_SB_V3_OK);
 assert(memcmp(&source,&decoded,sizeof source)==0);
 decoded=before;bytes[80]^=1u;
 assert(nus_fs_superblock_v3_decode(bytes,sizeof bytes,&decoded)==NUS_FS_SB_V3_BAD_CHECKSUM);
 assert(memcmp(&decoded,&before,sizeof decoded)==0);bytes[80]^=1u;
 bytes[150]=1u;
 assert(nus_fs_superblock_v3_decode(bytes,sizeof bytes,&decoded)==NUS_FS_SB_V3_BAD_RESERVED);
 assert(memcmp(&decoded,&before,sizeof decoded)==0);bytes[150]=0u;
 bytes[0]^=1u;
 assert(nus_fs_superblock_v3_decode(bytes,sizeof bytes,&decoded)==NUS_FS_SB_V3_BAD_MAGIC);
 assert(memcmp(&decoded,&before,sizeof decoded)==0);return 0;
}
