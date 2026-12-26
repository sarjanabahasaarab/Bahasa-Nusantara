#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-v3-partition-formatter.h"
#define DISK_BLOCKS 4096u
#define PART_START 2048u
#define PART_BLOCKS 256u
#define BS 512u
#define JOURNAL_BLOCKS 20u
typedef struct { uint8_t bytes[DISK_BLOCKS*BS]; unsigned writes,flushes; } disk_t;
static int rd(void*p,uint64_t l,uint64_t n,void*b){disk_t*d=p;if(l>DISK_BLOCKS||n>DISK_BLOCKS-l)return -1;memcpy(b,d->bytes+(size_t)l*BS,(size_t)n*BS);return 0;}
static int wr(void*p,uint64_t l,uint64_t n,const void*b){disk_t*d=p;if(l>DISK_BLOCKS||n>DISK_BLOCKS-l)return -1;memcpy(d->bytes+(size_t)l*BS,b,(size_t)n*BS);d->writes++;return 0;}
static int fl(void*p){((disk_t*)p)->flushes++;return 0;}
int main(void){
 disk_t disk;memset(&disk,0,sizeof disk);memset(disk.bytes,0xA5,sizeof disk.bytes);
 nus_block_device parent={&disk,DISK_BLOCKS,BS,rd,wr};
 nus_fs_v3_format_target target={PART_START,PART_BLOCKS,BS,{0}};
 nus_fs_v3_format_authorization auth={PART_START,PART_BLOCKS,BS,{0},NUS_FS_V3_FORMAT_CONFIRMATION};
 nus_fs_v3_format_layout layout;
 uint8_t bitmap[BS],inode[2u*BS],directory[11u*BS],payload[14u*BS],journal[BS],super[BS];
 nus_fs_v3_format_workspace workspace={bitmap,sizeof bitmap,inode,sizeof inode,directory,sizeof directory,payload,sizeof payload,journal,sizeof journal,super,sizeof super};
 for(size_t i=0;i<sizeof target.device_identity;i++)target.device_identity[i]=(uint8_t)(i+3u);
 memcpy(auth.confirmed_device_identity,target.device_identity,sizeof target.device_identity);
 assert(nus_fs_v3_format_plan_create(PART_BLOCKS,BS,2u,JOURNAL_BLOCKS,1u,&layout)==NUS_FS_V3_PLAN_OK);
 assert(nus_fs_format_v3_partition_durable(&parent,&disk,fl,&target,&auth,&layout,&workspace)==NUS_FS_V3_FORMAT_OK);
 assert(memcmp(disk.bytes+(size_t)PART_START*BS,"NUSFS003",8u)==0);
 for(size_t i=0;i<(size_t)PART_START*BS;i++)assert(disk.bytes[i]==0xA5);
 for(size_t i=(size_t)(PART_START+PART_BLOCKS)*BS;i<sizeof disk.bytes;i++)assert(disk.bytes[i]==0xA5);
 assert(disk.flushes>=10u&&disk.writes>0u);
 {
  unsigned before=disk.writes;
  nus_fs_v3_format_target bad=target;bad.partition_start_lba=DISK_BLOCKS-8u;
  nus_fs_v3_format_result result=nus_fs_format_v3_partition_durable(&parent,&disk,fl,&bad,&auth,&layout,&workspace);
  assert(result==NUS_FS_V3_FORMAT_TARGET_MISMATCH);
  assert(disk.writes==before);
 }
 return 0;
}
