#include "09-fs-file-stage-stream.h"
#include "09-extent-map-io.h"
#include "09-sha256.h"
#include <string.h>
static int overlaps(const void*a,size_t an,const void*b,size_t bn){
 uintptr_t aa=(uintptr_t)a,bb=(uintptr_t)b;
 if(an>UINTPTR_MAX-aa||bn>UINTPTR_MAX-bb)return 1;
 return aa<bb+bn&&bb<aa+an;
}
static int release_extents(nus_fs_block_bitmap*a,const nus_fs_data_extent*e,size_t n){
 int ok=1;
 for(size_t i=0;i<n;++i)for(uint64_t j=0;j<e[i].block_count;++j)
  if(nus_fs_block_release(a,e[i].physical_lba+j)!=NUS_FS_BITMAP_OK)ok=0;
 return ok;
}
static int release_map(nus_fs_block_bitmap*a,uint64_t start,uint64_t count){
 int ok=1;
 for(uint64_t i=0;i<count;++i)
  if(nus_fs_block_release(a,start+i)!=NUS_FS_BITMAP_OK)ok=0;
 return ok;
}
nus_fs_stream_stage_result nus_fs_file_stage_durable_stream(
 const nus_fs_journal_durable_device*durable,nus_fs_block_bitmap*allocator,
 uint64_t first_data_lba,nus_fs_source_read_at_fn read_at,void*source_context,
 uint64_t file_size,const uint8_t expected_sha256[32],
 nus_fs_data_extent*extents,size_t extent_capacity,
 uint8_t*map_scratch,size_t map_capacity,
 uint8_t*block_scratch,size_t block_capacity,
 uint64_t*map_lba_out,uint64_t*map_blocks_out,
 size_t*extent_count_out,uint64_t*data_written_out){
 const nus_block_device*dev;
 uint64_t needed,remaining,offset=0u,map_start=0u,map_blocks=0u,data_written=0u;
 size_t count=0u,map_bytes,map_block_count;
 nus_sha256_context hash;uint8_t digest[32],difference=0u;
 nus_fs_stream_stage_result result=NUS_FS_STREAM_STAGE_OK;
 if(!durable||!durable->device||!durable->flush||!allocator||!allocator->bitmap||
    !expected_sha256||!extents||!extent_capacity||!map_scratch||!block_scratch||
    !map_lba_out||!map_blocks_out||!extent_count_out||!data_written_out||
    (file_size!=0u&&!read_at))return NUS_FS_STREAM_STAGE_INVALID;
 dev=durable->device;
 if(!dev->write_blocks||!dev->block_size||!dev->total_blocks||
    dev->total_blocks!=allocator->total_blocks||
    allocator->first_allocatable_block!=first_data_lba||
    first_data_lba>=dev->total_blocks)return NUS_FS_STREAM_STAGE_INVALID;
 if(dev->block_size>block_capacity||
    extent_capacity>SIZE_MAX/sizeof(*extents))return NUS_FS_STREAM_STAGE_CAPACITY;
 if(overlaps(extents,extent_capacity*sizeof(*extents),allocator,sizeof(*allocator))||
    overlaps(extents,extent_capacity*sizeof(*extents),allocator->bitmap,allocator->bitmap_bytes)||
    overlaps(extents,extent_capacity*sizeof(*extents),durable,sizeof(*durable))||
    overlaps(extents,extent_capacity*sizeof(*extents),dev,sizeof(*dev))||
    overlaps(extents,extent_capacity*sizeof(*extents),map_scratch,map_capacity)||
    overlaps(extents,extent_capacity*sizeof(*extents),block_scratch,block_capacity)||
    overlaps(extents,extent_capacity*sizeof(*extents),expected_sha256,32u)||
    overlaps(expected_sha256,32u,allocator,sizeof(*allocator))||
    overlaps(expected_sha256,32u,allocator->bitmap,allocator->bitmap_bytes)||
    overlaps(expected_sha256,32u,durable,sizeof(*durable))||
    overlaps(expected_sha256,32u,dev,sizeof(*dev))||
    overlaps(map_scratch,map_capacity,block_scratch,block_capacity)||
    overlaps(map_scratch,map_capacity,allocator,sizeof(*allocator))||
    overlaps(block_scratch,block_capacity,allocator,sizeof(*allocator))||
    overlaps(map_scratch,map_capacity,allocator->bitmap,allocator->bitmap_bytes)||
    overlaps(block_scratch,block_capacity,allocator->bitmap,allocator->bitmap_bytes)||
    overlaps(map_scratch,map_capacity,durable,sizeof(*durable))||
    overlaps(block_scratch,block_capacity,durable,sizeof(*durable))||
    overlaps(map_scratch,map_capacity,dev,sizeof(*dev))||
    overlaps(block_scratch,block_capacity,dev,sizeof(*dev))||
    overlaps(map_scratch,map_capacity,expected_sha256,32u)||
    overlaps(block_scratch,block_capacity,expected_sha256,32u)||
    overlaps(map_lba_out,sizeof(*map_lba_out),map_blocks_out,sizeof(*map_blocks_out))||
    overlaps(map_lba_out,sizeof(*map_lba_out),extent_count_out,sizeof(*extent_count_out))||
    overlaps(map_lba_out,sizeof(*map_lba_out),data_written_out,sizeof(*data_written_out))||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),extent_count_out,sizeof(*extent_count_out))||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),data_written_out,sizeof(*data_written_out))||
    overlaps(extent_count_out,sizeof(*extent_count_out),data_written_out,sizeof(*data_written_out))||
    overlaps(map_lba_out,sizeof(*map_lba_out),allocator,sizeof(*allocator))||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),allocator,sizeof(*allocator))||
    overlaps(extent_count_out,sizeof(*extent_count_out),allocator,sizeof(*allocator))||
    overlaps(data_written_out,sizeof(*data_written_out),allocator,sizeof(*allocator))||
    overlaps(map_lba_out,sizeof(*map_lba_out),allocator->bitmap,allocator->bitmap_bytes)||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),allocator->bitmap,allocator->bitmap_bytes)||
    overlaps(extent_count_out,sizeof(*extent_count_out),allocator->bitmap,allocator->bitmap_bytes)||
    overlaps(data_written_out,sizeof(*data_written_out),allocator->bitmap,allocator->bitmap_bytes)||
    overlaps(map_lba_out,sizeof(*map_lba_out),durable,sizeof(*durable))||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),durable,sizeof(*durable))||
    overlaps(extent_count_out,sizeof(*extent_count_out),durable,sizeof(*durable))||
    overlaps(data_written_out,sizeof(*data_written_out),durable,sizeof(*durable))||
    overlaps(map_lba_out,sizeof(*map_lba_out),dev,sizeof(*dev))||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),dev,sizeof(*dev))||
    overlaps(extent_count_out,sizeof(*extent_count_out),dev,sizeof(*dev))||
    overlaps(data_written_out,sizeof(*data_written_out),dev,sizeof(*dev))||
    overlaps(map_lba_out,sizeof(*map_lba_out),expected_sha256,32u)||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),expected_sha256,32u)||
    overlaps(extent_count_out,sizeof(*extent_count_out),expected_sha256,32u)||
    overlaps(data_written_out,sizeof(*data_written_out),expected_sha256,32u)||
    overlaps(map_lba_out,sizeof(*map_lba_out),map_scratch,map_capacity)||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),map_scratch,map_capacity)||
    overlaps(extent_count_out,sizeof(*extent_count_out),map_scratch,map_capacity)||
    overlaps(data_written_out,sizeof(*data_written_out),map_scratch,map_capacity)||
    overlaps(map_lba_out,sizeof(*map_lba_out),block_scratch,block_capacity)||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),block_scratch,block_capacity)||
    overlaps(extent_count_out,sizeof(*extent_count_out),block_scratch,block_capacity)||
    overlaps(data_written_out,sizeof(*data_written_out),block_scratch,block_capacity)||
    overlaps(map_lba_out,sizeof(*map_lba_out),extents,extent_capacity*sizeof(*extents))||
    overlaps(map_blocks_out,sizeof(*map_blocks_out),extents,extent_capacity*sizeof(*extents))||
    overlaps(extent_count_out,sizeof(*extent_count_out),extents,extent_capacity*sizeof(*extents))||
    overlaps(data_written_out,sizeof(*data_written_out),extents,extent_capacity*sizeof(*extents)))
  return NUS_FS_STREAM_STAGE_INVALID;
 if(file_size==0u){
  nus_sha256_init(&hash);
  if(nus_sha256_final(&hash,digest)!=0)return NUS_FS_STREAM_STAGE_INVALID;
  for(size_t i=0;i<32u;++i)difference|=(uint8_t)(digest[i]^expected_sha256[i]);
  if(difference)return NUS_FS_STREAM_STAGE_HASH_MISMATCH;
  *map_lba_out=0u;*map_blocks_out=0u;*extent_count_out=0u;*data_written_out=0u;
  return NUS_FS_STREAM_STAGE_OK;
 }
 needed=file_size/dev->block_size+((file_size%dev->block_size)!=0u);
 if(needed==0u)return NUS_FS_STREAM_STAGE_CAPACITY;
 memset(extents,0,extent_capacity*sizeof(*extents));
 for(uint64_t i=0;i<needed;++i){
  uint64_t block=0u;
  if(nus_fs_block_allocate(allocator,&block)!=NUS_FS_BITMAP_OK){
   result=NUS_FS_STREAM_STAGE_NO_SPACE;goto rollback;
  }
  if(block<first_data_lba||block>=dev->total_blocks){
   (void)nus_fs_block_release(allocator,block);result=NUS_FS_STREAM_STAGE_INVALID;goto rollback;
  }
  if(count!=0u&&extents[count-1u].physical_lba+extents[count-1u].block_count==block)
   ++extents[count-1u].block_count;
  else{
   if(count==extent_capacity){(void)nus_fs_block_release(allocator,block);result=NUS_FS_STREAM_STAGE_EXTENTS;goto rollback;}
   extents[count]=(nus_fs_data_extent){i,block,1u};++count;
  }
 }
 nus_sha256_init(&hash);remaining=file_size;
 for(size_t i=0;i<count&&remaining!=0u;++i){
  for(uint64_t j=0;j<extents[i].block_count&&remaining!=0u;++j){
   size_t request=remaining<dev->block_size?(size_t)remaining:(size_t)dev->block_size;
   size_t received=0u;
   memset(block_scratch,0,dev->block_size);
   if(read_at(source_context,offset,block_scratch,request,&received)!=0||received!=request){
    result=NUS_FS_STREAM_STAGE_SOURCE;goto rollback;
   }
   if(nus_sha256_update(&hash,block_scratch,request)!=0){
    result=NUS_FS_STREAM_STAGE_SOURCE;goto rollback;
   }
   if(nus_block_device_write(dev,extents[i].physical_lba+j,1u,
        block_scratch,dev->block_size)!=NUS_BLOCK_IO_OK){
    result=NUS_FS_STREAM_STAGE_DATA_IO;goto rollback;
   }
   offset+=(uint64_t)request;remaining-=(uint64_t)request;++data_written;
  }
 }
 if(remaining!=0u||nus_sha256_final(&hash,digest)!=0){
  result=NUS_FS_STREAM_STAGE_SOURCE;goto rollback;
 }
 for(size_t i=0;i<32u;++i)difference|=(uint8_t)(digest[i]^expected_sha256[i]);
 if(difference){result=NUS_FS_STREAM_STAGE_HASH_MISMATCH;goto rollback;}
 if(durable->flush(durable->flush_context)!=0){
  result=NUS_FS_STREAM_STAGE_FLUSH;goto rollback;
 }
 if(count>(SIZE_MAX-NUS_FS_EXTENT_MAP_HEADER_BYTES)/NUS_FS_EXTENT_MAP_RECORD_BYTES){
  result=NUS_FS_STREAM_STAGE_CAPACITY;goto rollback;
 }
 map_bytes=NUS_FS_EXTENT_MAP_HEADER_BYTES+count*NUS_FS_EXTENT_MAP_RECORD_BYTES;
 map_block_count=map_bytes/dev->block_size+((map_bytes%dev->block_size)!=0u);
 if(map_block_count==0u||map_block_count>SIZE_MAX/dev->block_size||
    map_block_count*dev->block_size>map_capacity){
  result=NUS_FS_STREAM_STAGE_CAPACITY;goto rollback;
 }
 for(size_t i=0;i<map_block_count;++i){
  uint64_t block=0u;
  if(nus_fs_block_allocate(allocator,&block)!=NUS_FS_BITMAP_OK){
   result=NUS_FS_STREAM_STAGE_NO_SPACE;goto rollback;
  }
  if(i==0u)map_start=block;
  else if(block!=map_start+(uint64_t)i){
   (void)nus_fs_block_release(allocator,block);result=NUS_FS_STREAM_STAGE_EXTENTS;goto rollback;
  }
  ++map_blocks;
 }
 memset(map_scratch,0,map_block_count*dev->block_size);
 {
  size_t encoded=0u;
  if(nus_fs_extent_map_encode(extents,count,map_scratch,
      map_block_count*dev->block_size,&encoded)!=NUS_FS_EXTENT_MAP_OK||
      encoded!=map_bytes){result=NUS_FS_STREAM_STAGE_MAP_IO;goto rollback;}
 }
 if(nus_block_device_write(dev,map_start,map_blocks,map_scratch,
      map_block_count*dev->block_size)!=NUS_BLOCK_IO_OK){
  result=NUS_FS_STREAM_STAGE_MAP_IO;goto rollback;
 }
 if(durable->flush(durable->flush_context)!=0){
  result=NUS_FS_STREAM_STAGE_FLUSH;goto rollback;
 }
 *map_lba_out=map_start;*map_blocks_out=map_blocks;
 *extent_count_out=count;*data_written_out=data_written;
 memset(digest,0,sizeof digest);return NUS_FS_STREAM_STAGE_OK;
rollback:
 {
  int ok=release_extents(allocator,extents,count);
  if(map_blocks!=0u)ok=release_map(allocator,map_start,map_blocks)&&ok;
  memset(extents,0,extent_capacity*sizeof(*extents));
  memset(digest,0,sizeof digest);memset(&hash,0,sizeof hash);
  if(!ok)return NUS_FS_STREAM_STAGE_ROLLBACK;
 }
 return result;
}
