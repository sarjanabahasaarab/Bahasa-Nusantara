#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-file-stage.h"
#include "09-extent-map-format.h"
#define BS 512u
#define MAX_BLOCKS 64u
typedef struct {
 uint8_t bytes[MAX_BLOCKS*BS];
 uint64_t fail_lba;
 int fail_write;
 unsigned writes,flushes,fail_flush_at;
} disk_t;
static int rd(void*p,uint64_t l,uint64_t n,void*b){
 disk_t*d=p;if(l>MAX_BLOCKS||n>MAX_BLOCKS-l)return -1;
 memcpy(b,d->bytes+(size_t)l*BS,(size_t)n*BS);return 0;
}
static int wr(void*p,uint64_t l,uint64_t n,const void*b){
 disk_t*d=p;if(l>MAX_BLOCKS||n>MAX_BLOCKS-l)return -1;
 if(d->fail_write&&l<=d->fail_lba&&d->fail_lba<l+n)return -1;
 memcpy(d->bytes+(size_t)l*BS,b,(size_t)n*BS);d->writes++;return 0;
}
static int fl(void*p){
 disk_t*d=p;d->flushes++;
 return d->fail_flush_at!=0u&&d->flushes==d->fail_flush_at?-1:0;
}
static void setup(disk_t*d,nus_block_device*dev,nus_fs_block_bitmap*a,uint8_t*bitmap){
 memset(d,0,sizeof *d);
 *dev=(nus_block_device){d,MAX_BLOCKS,BS,rd,wr};
 assert(nus_fs_block_bitmap_init(a,bitmap,(MAX_BLOCKS+7u)/8u,MAX_BLOCKS,8u)==NUS_FS_BITMAP_OK);
}
int main(void){
 disk_t disk; nus_block_device dev; nus_fs_block_bitmap alloc;
 uint8_t bitmap[8],map[BS],block[BS],file[700];
 nus_fs_data_extent ext[16],decoded[16];size_t count=99u,decoded_count=0u;
 uint64_t map_lba=99u,map_blocks=99u,written=99u;
 nus_fs_journal_durable_device durable;
 for(size_t i=0;i<sizeof file;i++)file[i]=(uint8_t)(i*13u);
 setup(&disk,&dev,&alloc,bitmap);durable=(nus_fs_journal_durable_device){&dev,&disk,fl};
 assert(nus_fs_file_stage_durable(&durable,&alloc,8u,file,sizeof file,ext,16u,
   map,sizeof map,block,sizeof block,&map_lba,&map_blocks,&count,&written)==NUS_FS_FILE_STAGE_OK);
 assert(count==1u&&ext[0].logical_block==0u&&ext[0].physical_lba==8u&&ext[0].block_count==2u);
 assert(map_lba==10u&&map_blocks==1u&&written==2u&&alloc.allocated_count==11u);
 assert(disk.flushes==2u&&disk.writes==3u);
 assert(memcmp(disk.bytes+8u*BS,file,BS)==0);
 assert(memcmp(disk.bytes+9u*BS,file+BS,sizeof file-BS)==0);
 for(size_t i=sizeof file-BS;i<BS;i++)assert(disk.bytes[9u*BS+i]==0u);
 assert(memcmp(disk.bytes+10u*BS,"NUSEXT01",8u)==0);
 assert(nus_fs_extent_map_decode(disk.bytes+10u*BS,BS,decoded,16u,&decoded_count)==NUS_FS_EXTENT_MAP_OK);
 assert(decoded_count==1u&&decoded[0].physical_lba==8u&&decoded[0].block_count==2u);

 /* Insufficient map block space rolls back all data reservations. */
 {
  uint8_t small_bitmap[2];nus_fs_block_bitmap small;
  nus_block_device small_dev={&disk,10u,BS,rd,wr};
  nus_fs_journal_durable_device small_durable={&small_dev,&disk,fl};
  assert(nus_fs_block_bitmap_init(&small,small_bitmap,sizeof small_bitmap,10u,8u)==NUS_FS_BITMAP_OK);
  map_lba=77u;map_blocks=78u;count=79u;written=80u;
  assert(nus_fs_file_stage_durable(&small_durable,&small,8u,file,sizeof file,ext,16u,
    map,sizeof map,block,sizeof block,&map_lba,&map_blocks,&count,&written)==NUS_FS_FILE_STAGE_NO_SPACE);
  assert(small.allocated_count==8u&&map_lba==77u&&map_blocks==78u&&count==79u&&written==80u);
 }
 /* Data flush failure releases every reservation. */
 {
  uint8_t bm[8];nus_fs_block_bitmap a;setup(&disk,&dev,&a,bm);
  durable=(nus_fs_journal_durable_device){&dev,&disk,fl};disk.fail_flush_at=1u;
  assert(nus_fs_file_stage_durable(&durable,&a,8u,file,sizeof file,ext,16u,
    map,sizeof map,block,sizeof block,&map_lba,&map_blocks,&count,&written)==NUS_FS_FILE_STAGE_FLUSH);
  assert(a.allocated_count==8u);
 }
 /* Device write failure releases data and map reservations. */
 {
  uint8_t bm[4];nus_fs_block_bitmap a;setup(&disk,&dev,&a,bm);
  durable=(nus_fs_journal_durable_device){&dev,&disk,fl};disk.fail_write=1;disk.fail_lba=9u;
  assert(nus_fs_file_stage_durable(&durable,&a,8u,file,sizeof file,ext,16u,
    map,sizeof map,block,sizeof block,&map_lba,&map_blocks,&count,&written)==NUS_FS_FILE_STAGE_DATA_IO);
  assert(a.allocated_count==8u);
 }
 /* Extent-map write failure rolls back the map and data reservations. */
 {
  uint8_t bm[4];nus_fs_block_bitmap a;setup(&disk,&dev,&a,bm);
  durable=(nus_fs_journal_durable_device){&dev,&disk,fl};disk.fail_write=1;disk.fail_lba=10u;
  assert(nus_fs_file_stage_durable(&durable,&a,8u,file,sizeof file,ext,16u,
    map,sizeof map,block,sizeof block,&map_lba,&map_blocks,&count,&written)==NUS_FS_FILE_STAGE_MAP_IO);
  assert(a.allocated_count==8u);
 }
 /* The second flush fails after map write; all new allocations remain unpublished. */
 {
  uint8_t bm[4];nus_fs_block_bitmap a;setup(&disk,&dev,&a,bm);
  durable=(nus_fs_journal_durable_device){&dev,&disk,fl};disk.fail_flush_at=2u;
  assert(nus_fs_file_stage_durable(&durable,&a,8u,file,sizeof file,ext,16u,
    map,sizeof map,block,sizeof block,&map_lba,&map_blocks,&count,&written)==NUS_FS_FILE_STAGE_FLUSH);
  assert(a.allocated_count==8u);
 }

 /* A fragmented disk cannot provide a contiguous two-block extent-map run.
    Staging must release every data block and the partial map reservation. */
 {
  uint8_t fragmented_bitmap[8];
  nus_fs_block_bitmap fragmented;
  nus_block_device fragmented_dev;
  nus_fs_journal_durable_device fragmented_durable;
  uint8_t large_file[22u*BS];
  nus_fs_data_extent fragmented_extents[32];
  uint64_t out_lba=0xA1u,out_blocks=0xA2u,out_written=0xA3u;
  size_t out_count=0xA4u;
  memset(&disk,0,sizeof disk);
  fragmented_dev=(nus_block_device){&disk,MAX_BLOCKS,BS,rd,wr};
  assert(nus_fs_block_bitmap_init(&fragmented,fragmented_bitmap,
      sizeof fragmented_bitmap,MAX_BLOCKS,8u)==NUS_FS_BITMAP_OK);
  /* Occupy odd data blocks, leaving enough total space but no adjacent pair
     after the even blocks have been reserved for file data. */
  for(uint64_t b=9u;b<MAX_BLOCKS;b+=2u) {
   fragmented_bitmap[b/8u]|=(uint8_t)(1u<<(b%8u));
   ++fragmented.allocated_count;
  }
  fragmented_durable=(nus_fs_journal_durable_device){&fragmented_dev,&disk,fl};
  memset(large_file,0x6Du,sizeof large_file);
  uint64_t before=fragmented.allocated_count;
  assert(nus_fs_file_stage_durable(&fragmented_durable,&fragmented,8u,
    large_file,sizeof large_file,fragmented_extents,32u,map,sizeof map,
    block,sizeof block,&out_lba,&out_blocks,&out_count,&out_written)
    ==NUS_FS_FILE_STAGE_NO_SPACE);
  assert(fragmented.allocated_count==before);
  assert(out_lba==0xA1u&&out_blocks==0xA2u&&out_count==0xA4u&&out_written==0xA3u);
  assert(disk.writes==0u&&disk.flushes==0u);
  for(uint64_t b=8u;b<MAX_BLOCKS;b+=2u)
   assert((fragmented_bitmap[b/8u]&(uint8_t)(1u<<(b%8u)))==0u);
 }

 /* Empty file is a valid zero-allocation staging result. */
 {
  uint8_t bm[4];nus_fs_block_bitmap a;setup(&disk,&dev,&a,bm);
  durable=(nus_fs_journal_durable_device){&dev,&disk,fl};
  assert(nus_fs_file_stage_durable(&durable,&a,8u,0,0u,ext,16u,
    map,sizeof map,block,sizeof block,&map_lba,&map_blocks,&count,&written)==NUS_FS_FILE_STAGE_OK);
  assert(map_lba==0u&&map_blocks==0u&&count==0u&&written==0u&&a.allocated_count==8u);
 }
 return 0;
}
