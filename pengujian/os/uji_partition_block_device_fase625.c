#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-partition-block-device.h"

#define BLOCKS 32u
#define BS 512u
typedef struct { uint8_t bytes[BLOCKS*BS]; unsigned reads,writes,flushes; } disk_t;
static int read_blocks(void *p,uint64_t l,uint64_t n,void *b){
 disk_t*d=p;if(l>BLOCKS||n>BLOCKS-l)return -1;memcpy(b,d->bytes+(size_t)l*BS,(size_t)n*BS);d->reads++;return 0;
}
static int write_blocks(void *p,uint64_t l,uint64_t n,const void*b){
 disk_t*d=p;if(l>BLOCKS||n>BLOCKS-l)return -1;memcpy(d->bytes+(size_t)l*BS,b,(size_t)n*BS);d->writes++;return 0;
}
static int flush_disk(void*p){((disk_t*)p)->flushes++;return 0;}
int main(void){
 disk_t disk;memset(&disk,0,sizeof disk);
 nus_block_device parent={&disk,BLOCKS,BS,read_blocks,write_blocks},slice;
 nus_partition_block_device_context ctx;
 uint8_t in[BS],out[BS];memset(in,0x5a,sizeof in);
 assert(nus_partition_block_device_init(&ctx,&parent,8u,10u,&disk,flush_disk,&slice)==NUS_BLOCK_IO_OK);
 assert(slice.total_blocks==10u&&slice.block_size==BS);
 assert(nus_block_device_write(&slice,0u,1u,in,sizeof in)==NUS_BLOCK_IO_OK);
 assert(memcmp(disk.bytes+8u*BS,in,BS)==0);
 assert(nus_block_device_read(&slice,0u,1u,out,sizeof out)==NUS_BLOCK_IO_OK);
 assert(memcmp(in,out,BS)==0);
 assert(nus_block_device_write(&slice,9u,1u,in,sizeof in)==NUS_BLOCK_IO_OK);
 assert(nus_block_device_write(&slice,10u,1u,in,sizeof in)==NUS_BLOCK_IO_RANGE);
 assert(nus_block_device_read(&slice,9u,2u,out,sizeof out)==NUS_BLOCK_IO_RANGE);
 assert(disk.writes==2u&&disk.reads==1u);
 assert(nus_partition_block_device_flush(&ctx)==0&&disk.flushes==1u);
 assert(nus_partition_block_device_init(&ctx,&parent,31u,2u,&disk,flush_disk,&slice)==NUS_BLOCK_IO_INVALID);
 assert(nus_partition_block_device_init(&ctx,&parent,0u,0u,&disk,flush_disk,&slice)==NUS_BLOCK_IO_INVALID);
 return 0;
}
