#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-sha256.h"
#include "09-fs-file-stage-stream.h"
#include "09-extent-map-io.h"
#define BS 512u
#define BLOCKS 64u
typedef struct {uint8_t bytes[BLOCKS*BS];int fail_write;uint64_t fail_lba;unsigned writes,flushes;unsigned fail_flush_at;} disk_t;
typedef struct {const uint8_t*bytes;size_t size;uint64_t fail_at;int fail;} source_t;
static int rd(void*p,uint64_t l,uint64_t n,void*b){disk_t*d=p;if(l>BLOCKS||n>BLOCKS-l)return -1;memcpy(b,d->bytes+(size_t)l*BS,(size_t)n*BS);return 0;}
static int wr(void*p,uint64_t l,uint64_t n,const void*b){disk_t*d=p;if(l>BLOCKS||n>BLOCKS-l)return -1;if(d->fail_write&&l<=d->fail_lba&&d->fail_lba<l+n)return -1;memcpy(d->bytes+(size_t)l*BS,b,(size_t)n*BS);d->writes++;return 0;}
static int fl(void*p){disk_t*d=p;d->flushes++;return d->fail_flush_at&&d->flushes==d->fail_flush_at?-1:0;}
static int read_source(void*p,uint64_t offset,void*buffer,size_t requested,size_t*read_bytes){
 source_t*s=p;if(!s||!read_bytes||offset>s->size||requested>s->size-(size_t)offset)return -1;
 if(s->fail&&offset>=s->fail_at)return -1;
 memcpy(buffer,s->bytes+(size_t)offset,requested);*read_bytes=requested;return 0;
}
static void hash_bytes(const void*data,size_t length,uint8_t out[32]){
 nus_sha256_context c;nus_sha256_init(&c);assert(nus_sha256_update(&c,data,length)==0);assert(nus_sha256_final(&c,out)==0);
}
static void setup(disk_t*d,nus_block_device*dev,nus_fs_block_bitmap*a,uint8_t*bitmap){
 memset(d,0,sizeof *d);*dev=(nus_block_device){d,BLOCKS,BS,rd,wr};
 assert(nus_fs_block_bitmap_init(a,bitmap,8u,BLOCKS,8u)==NUS_FS_BITMAP_OK);
}
int main(void){
 uint8_t digest[32],empty_digest[32],abc_digest[32];
 hash_bytes(0,0u,empty_digest);
 const uint8_t empty_expected[32]={0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55};
 assert(memcmp(empty_digest,empty_expected,32u)==0);
 hash_bytes("abc",3u,abc_digest);
 const uint8_t abc_expected[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
 assert(memcmp(abc_digest,abc_expected,32u)==0);

 uint8_t source_bytes[1300];for(size_t i=0;i<sizeof source_bytes;i++)source_bytes[i]=(uint8_t)(i*29u+7u);
 hash_bytes(source_bytes,sizeof source_bytes,digest);
 source_t source={source_bytes,sizeof source_bytes,0u,0};
 disk_t disk;nus_block_device dev;nus_fs_block_bitmap alloc;uint8_t bitmap[8];
 setup(&disk,&dev,&alloc,bitmap);
 nus_fs_journal_durable_device durable={&dev,&disk,fl};
 uint64_t reserved0=0u,reserved1=0u,reserved2=0u;
 assert(nus_fs_block_allocate(&alloc,&reserved0)==NUS_FS_BITMAP_OK);
 assert(nus_fs_block_allocate(&alloc,&reserved1)==NUS_FS_BITMAP_OK);
 assert(nus_fs_block_allocate(&alloc,&reserved2)==NUS_FS_BITMAP_OK);
 assert(reserved0==8u&&reserved1==9u&&reserved2==10u);
 assert(nus_fs_block_release(&alloc,reserved1)==NUS_FS_BITMAP_OK);
 nus_fs_data_extent extents[8];uint8_t map[BS],block[BS];
 uint64_t map_lba=99u,map_blocks=98u,written=97u;size_t count=96u;
 assert(nus_fs_file_stage_durable_stream(&durable,&alloc,8u,read_source,&source,
  sizeof source_bytes,digest,extents,8u,map,sizeof map,block,sizeof block,
  &map_lba,&map_blocks,&count,&written)==NUS_FS_STREAM_STAGE_OK);
 assert(count==2u&&extents[0].logical_block==0u&&extents[0].physical_lba==9u&&extents[0].block_count==1u);
 assert(extents[1].logical_block==1u&&extents[1].physical_lba==11u&&extents[1].block_count==2u);
 assert(map_lba==13u&&map_blocks==1u&&written==3u&&disk.flushes==2u);
 assert(memcmp(disk.bytes+9u*BS,source_bytes,BS)==0);
 assert(memcmp(disk.bytes+11u*BS,source_bytes+BS,BS)==0);
 assert(memcmp(disk.bytes+12u*BS,source_bytes+2u*BS,sizeof source_bytes-2u*BS)==0);
 for(size_t i=sizeof source_bytes-2u*BS;i<BS;i++)assert(disk.bytes[12u*BS+i]==0u);
 nus_fs_data_extent decoded[8];size_t decoded_count=0u;
 assert(nus_fs_extent_map_decode(disk.bytes+13u*BS,BS,decoded,8u,&decoded_count)==NUS_FS_EXTENT_MAP_OK);
 assert(decoded_count==2u&&decoded[1].physical_lba==11u);

 /* A digest mismatch releases all data blocks and does not publish outputs. */
 {
  uint8_t bm[8];disk_t d;nus_block_device dv;nus_fs_block_bitmap a;setup(&d,&dv,&a,bm);
  nus_fs_journal_durable_device du={&dv,&d,fl};uint8_t wrong[32]={0};
  uint64_t ml=7u,mb=6u,dw=5u;size_t ec=4u;
  assert(nus_fs_file_stage_durable_stream(&du,&a,8u,read_source,&source,
   sizeof source_bytes,wrong,extents,8u,map,sizeof map,block,sizeof block,
   &ml,&mb,&ec,&dw)==NUS_FS_STREAM_STAGE_HASH_MISMATCH);
  assert(a.allocated_count==8u&&ml==7u&&mb==6u&&ec==4u&&dw==5u);
 }
 /* A short/error source read is fail-closed and releases reservations. */
 {
  uint8_t bm[8];disk_t d;nus_block_device dv;nus_fs_block_bitmap a;setup(&d,&dv,&a,bm);
  nus_fs_journal_durable_device du={&dv,&d,fl};source_t bad=source;bad.fail=1;bad.fail_at=512u;
  assert(nus_fs_file_stage_durable_stream(&du,&a,8u,read_source,&bad,
   sizeof source_bytes,digest,extents,8u,map,sizeof map,block,sizeof block,
   &map_lba,&map_blocks,&count,&written)==NUS_FS_STREAM_STAGE_SOURCE);
  assert(a.allocated_count==8u);
 }
 /* A device write failure rolls back data allocations. */
 {
  uint8_t bm[8];disk_t d;nus_block_device dv;nus_fs_block_bitmap a;setup(&d,&dv,&a,bm);
  nus_fs_journal_durable_device du={&dv,&d,fl};d.fail_write=1;d.fail_lba=9u;
  assert(nus_fs_file_stage_durable_stream(&du,&a,8u,read_source,&source,
   sizeof source_bytes,digest,extents,8u,map,sizeof map,block,sizeof block,
   &map_lba,&map_blocks,&count,&written)==NUS_FS_STREAM_STAGE_DATA_IO);
  assert(a.allocated_count==8u);
 }
 /* A map write failure rolls back both data and map allocations. */
 {
  uint8_t bm[8];disk_t d;nus_block_device dv;nus_fs_block_bitmap a;setup(&d,&dv,&a,bm);
  nus_fs_journal_durable_device du={&dv,&d,fl};d.fail_write=1;d.fail_lba=11u;
  assert(nus_fs_file_stage_durable_stream(&du,&a,8u,read_source,&source,
   sizeof source_bytes,digest,extents,8u,map,sizeof map,block,sizeof block,
   &map_lba,&map_blocks,&count,&written)==NUS_FS_STREAM_STAGE_MAP_IO);
  assert(a.allocated_count==8u);
 }
 /* A data flush failure releases every newly reserved block. */
 {
  uint8_t bm[8];disk_t d;nus_block_device dv;nus_fs_block_bitmap a;setup(&d,&dv,&a,bm);
  nus_fs_journal_durable_device du={&dv,&d,fl};d.fail_flush_at=1u;
  assert(nus_fs_file_stage_durable_stream(&du,&a,8u,read_source,&source,
   sizeof source_bytes,digest,extents,8u,map,sizeof map,block,sizeof block,
   &map_lba,&map_blocks,&count,&written)==NUS_FS_STREAM_STAGE_FLUSH);
  assert(a.allocated_count==8u);
 }
 /* Empty files are verified against SHA-256(empty) without allocating blocks. */
 {
  uint8_t bm[8];disk_t d;nus_block_device dv;nus_fs_block_bitmap a;setup(&d,&dv,&a,bm);
  nus_fs_journal_durable_device du={&dv,&d,fl};
  assert(nus_fs_file_stage_durable_stream(&du,&a,8u,0,0,0u,empty_digest,
   extents,8u,map,sizeof map,block,sizeof block,&map_lba,&map_blocks,&count,&written)==NUS_FS_STREAM_STAGE_OK);
  assert(a.allocated_count==8u&&map_lba==0u&&map_blocks==0u&&count==0u&&written==0u);
 }
 return 0;
}
