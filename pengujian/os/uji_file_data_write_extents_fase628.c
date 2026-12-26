#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-file-data-io.h"
#define BLOCKS 64u
#define BS 512u
typedef struct { uint8_t bytes[BLOCKS*BS]; uint64_t fail_lba; int fail; unsigned writes; } disk_t;
static int rd(void*p,uint64_t l,uint64_t n,void*b){disk_t*d=p;if(l>BLOCKS||n>BLOCKS-l)return -1;memcpy(b,d->bytes+(size_t)l*BS,(size_t)n*BS);return 0;}
static int wr(void*p,uint64_t l,uint64_t n,const void*b){disk_t*d=p;if(l>BLOCKS||n>BLOCKS-l)return -1;if(d->fail&&l==d->fail_lba)return -1;memcpy(d->bytes+(size_t)l*BS,b,(size_t)n*BS);d->writes++;return 0;}
int main(void){
 disk_t disk;memset(&disk,0xCC,sizeof disk);disk.fail=0;disk.writes=0;
 nus_block_device dev={&disk,BLOCKS,BS,rd,wr};
 uint8_t data[600],scratch[BS];uint64_t written=99u;
 for(size_t i=0;i<sizeof data;i++)data[i]=(uint8_t)(i&0xffu);
 nus_fs_data_extent ext[2]={{0u,10u,1u},{1u,20u,1u}};
 assert(nus_fs_file_write_extents(&dev,8u,ext,2u,data,sizeof data,scratch,sizeof scratch,&written)==NUS_FS_DATA_OK);
 assert(written==2u&&disk.writes==2u);
 assert(memcmp(disk.bytes+10u*BS,data,BS)==0);
 assert(memcmp(disk.bytes+20u*BS,data+BS,88u)==0);
 for(size_t i=88u;i<BS;i++)assert(disk.bytes[20u*BS+i]==0u);
 {
  unsigned before=disk.writes;written=77u;
  nus_fs_data_extent metadata={0u,0u,0u}; metadata.logical_block=0u;metadata.physical_lba=2u;metadata.block_count=2u;
  assert(nus_fs_file_write_extents(&dev,8u,&metadata,1u,data,sizeof data,scratch,sizeof scratch,&written)==NUS_FS_DATA_RANGE);
  assert(written==0u&&disk.writes==before);
 }
 {
  unsigned before=disk.writes;written=77u;
  nus_fs_data_extent overlap[2]={{0u,12u,1u},{1u,12u,1u}};
  assert(nus_fs_file_write_extents(&dev,8u,overlap,2u,data,sizeof data,scratch,sizeof scratch,&written)==NUS_FS_DATA_EXTENT_CORRUPT);
  assert(written==0u&&disk.writes==before);
 }
 {
  unsigned before=disk.writes;written=77u;
  nus_fs_data_extent short_map={0u,30u,1u};
  assert(nus_fs_file_write_extents(&dev,8u,&short_map,1u,data,sizeof data,scratch,sizeof scratch,&written)==NUS_FS_DATA_EXTENT_CORRUPT);
  assert(written==0u&&disk.writes==before);
 }
 {
  written=77u;disk.fail=1;disk.fail_lba=20u;
  assert(nus_fs_file_write_extents(&dev,8u,ext,2u,data,sizeof data,scratch,sizeof scratch,&written)==NUS_FS_DATA_DEVICE);
  assert(written==1u);
  disk.fail=0;
 }
 {
  written=77u;
  assert(nus_fs_file_write_extents(&dev,8u,ext,2u,data,sizeof data,data,sizeof scratch,&written)==NUS_FS_DATA_INVALID);
  assert(written==77u);
  assert(nus_fs_file_write_extents(&dev,8u,0,0u,0,0u,scratch,sizeof scratch,&written)==NUS_FS_DATA_OK);
  assert(written==0u);
 }
 return 0;
}
