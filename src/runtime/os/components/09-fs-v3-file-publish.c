#include "09-fs-v3-file-publish.h"
#include <string.h>

static int ranges_overlap(const void *a,size_t an,const void *b,size_t bn) {
 uintptr_t aa=(uintptr_t)a,bb=(uintptr_t)b;
 if(an>UINTPTR_MAX-aa||bn>UINTPTR_MAX-bb)return 1;
 return aa<bb+bn&&bb<aa+an;
}
static const nus_fs_inode_v2_slot *find_slot(
 const nus_fs_inode_v2_table *table,uint64_t number) {
 for(size_t i=0;i<table->capacity;++i)
  if(table->slots[i].occupied&&table->slots[i].inode.metadata.inode_number==number)
   return &table->slots[i];
 return 0;
}
static nus_fs_v3_file_publish_result verify_staged_extents(
 const nus_block_device *device,const nus_fs_v3_mount *mount,
 uint64_t size,uint64_t map_lba,uint64_t map_blocks,
 uint8_t *map_buffer,size_t map_capacity,
 nus_fs_data_extent *extents,size_t extent_capacity,size_t *extent_count) {
 nus_fs_inode_v2 inode={0};
 uint64_t map_read=0u,logical=0u,needed;
 if(size==0u) {
  if(map_lba!=0u||map_blocks!=0u) return NUS_FS_V3_FILE_PUBLISH_EXTENT;
  *extent_count=0u; return NUS_FS_V3_FILE_PUBLISH_OK;
 }
 if(map_lba<mount->layout.data_start||map_lba>=mount->layout.total_blocks||
    map_blocks==0u||map_blocks>mount->layout.total_blocks-map_lba)
  return NUS_FS_V3_FILE_PUBLISH_EXTENT;
 for(uint64_t b=0;b<map_blocks;++b)
  if(!nus_fs_block_is_allocated(&mount->allocator,map_lba+b))
   return NUS_FS_V3_FILE_PUBLISH_EXTENT;
 inode.metadata.inode_number=1u; inode.metadata.size_bytes=size;
 inode.metadata.created_ns=1u; inode.metadata.modified_ns=1u;
 inode.metadata.permissions=0400u; inode.metadata.link_count=1u;
 inode.metadata.type=NUS_FS_NODE_REGULAR;
 inode.extent_map_lba=map_lba; inode.extent_map_blocks=map_blocks;
 if(nus_fs_inode_extent_map_load(device,&inode,map_buffer,map_capacity,
       extents,extent_capacity,extent_count,&map_read)!=NUS_FS_INODE_EXTENT_IO_OK||
    map_read!=map_blocks) return NUS_FS_V3_FILE_PUBLISH_EXTENT;
 needed=size/device->block_size+((size%device->block_size)!=0u);
 for(size_t i=0;i<*extent_count;++i) {
  const nus_fs_data_extent *e=&extents[i];
  if(e->physical_lba<mount->layout.data_start||
     e->physical_lba>=mount->layout.total_blocks||
     e->block_count>mount->layout.total_blocks-e->physical_lba||
     e->block_count>UINT64_MAX-logical)
   return NUS_FS_V3_FILE_PUBLISH_EXTENT;
  logical+=e->block_count;
  for(uint64_t j=0;j<e->block_count;++j) {
   uint64_t block=e->physical_lba+j;
   if(!nus_fs_block_is_allocated(&mount->allocator,block)||
      (block>=map_lba&&block-map_lba<map_blocks))
    return NUS_FS_V3_FILE_PUBLISH_EXTENT;
  }
 }
 return logical==needed?NUS_FS_V3_FILE_PUBLISH_OK:NUS_FS_V3_FILE_PUBLISH_EXTENT;
}
nus_fs_v3_file_publish_result nus_fs_v3_publish_staged_regular_file(
 const nus_fs_journal_durable_device *durable,nus_fs_v3_mount *mount,
 nus_fs_inode_v2_table *inode_table,nus_fs_directory_table *directories,
 uint64_t root_inode,uint64_t parent_inode,const char *name,size_t name_length,
 uint64_t file_size,uint64_t created_ns,uint64_t modified_ns,
 uint32_t owner_id,uint32_t group_id,uint32_t permissions,
 uint64_t map_lba,uint64_t map_blocks,
 uint64_t last_sequence,uint64_t sequence,
 nus_fs_v3_file_publish_workspace *w,uint64_t *new_inode_out) {
 const nus_block_device *dev;
 nus_fs_inode_v2_table candidate_inodes;
 nus_fs_directory_table candidate_dirs;
 nus_fs_inode_v2 inode={0};
 uint64_t new_number=0u,bitmap_bytes64,inode_bytes64,dir_bytes64;
 size_t extent_count=0u,free_slot=SIZE_MAX;
 nus_fs_v3_file_publish_result result;
 if(!durable||!durable->device||!durable->flush||!mount||!mount->mounted||
    !inode_table||!inode_table->slots||!inode_table->capacity||
    !directories||!directories->entries||!directories->capacity||
    !root_inode||!parent_inode||!name||!name_length||
    permissions>0777u||modified_ns<created_ns||!w||!new_inode_out||
    !w->bitmap_image||!w->inode_image||!w->directory_image||
    !w->payload_scratch||!w->journal_header_scratch||!w->extent_map_scratch||
    !w->extent_scratch||!w->candidate_inode_slots||!w->candidate_directory_entries||
    !sequence||sequence<=last_sequence)
  return NUS_FS_V3_FILE_PUBLISH_INVALID;
 dev=durable->device;
 if(nus_fs_v3_format_layout_validate(&mount->layout)!=NUS_FS_V3_PLAN_OK||
    dev->block_size!=mount->layout.block_size||
    dev->total_blocks!=mount->layout.total_blocks||
    mount->allocator.total_blocks!=mount->layout.total_blocks||
    mount->allocator.first_allocatable_block!=mount->layout.data_start||
    mount->allocator.bitmap_bytes<mount->layout.bitmap_bytes||
    inode_table->count>inode_table->capacity||
    directories->count>directories->capacity||
    w->candidate_inode_capacity<inode_table->capacity||
    w->candidate_directory_capacity<directories->capacity||
    w->candidate_inode_slots==inode_table->slots||
    w->candidate_directory_entries==directories->entries)
  return NUS_FS_V3_FILE_PUBLISH_INVALID;
 if(!find_slot(inode_table,parent_inode)||
    find_slot(inode_table,parent_inode)->inode.metadata.type!=NUS_FS_NODE_DIRECTORY)
  return NUS_FS_V3_FILE_PUBLISH_PARENT;
 if(!find_slot(inode_table,root_inode)||
    find_slot(inode_table,root_inode)->inode.metadata.type!=NUS_FS_NODE_DIRECTORY)
  return NUS_FS_V3_FILE_PUBLISH_PARENT;
 for(size_t i=0;i<inode_table->capacity;++i) {
  if(inode_table->slots[i].occupied) {
   uint64_t n=inode_table->slots[i].inode.metadata.inode_number;
   if(n>=new_number) { if(n==UINT64_MAX)return NUS_FS_V3_FILE_PUBLISH_INODE_FULL; new_number=n+1u; }
  } else if(free_slot==SIZE_MAX) free_slot=i;
 }
 if(free_slot==SIZE_MAX||free_slot>=inode_table->capacity||
    inode_table->count>=inode_table->capacity)
  return NUS_FS_V3_FILE_PUBLISH_INODE_FULL;
 if(nus_fs_directory_find(directories,parent_inode,name,name_length))
  return NUS_FS_V3_FILE_PUBLISH_DUPLICATE;
 if(inode_table->capacity>SIZE_MAX/sizeof(*inode_table->slots)||
    directories->capacity>SIZE_MAX/sizeof(*directories->entries)||
    w->extent_capacity>SIZE_MAX/sizeof(*w->extent_scratch))
  return NUS_FS_V3_FILE_PUBLISH_CAPACITY;
 if(ranges_overlap(w->candidate_inode_slots,inode_table->capacity*sizeof(*inode_table->slots),
       inode_table->slots,inode_table->capacity*sizeof(*inode_table->slots))||
    ranges_overlap(w->candidate_directory_entries,directories->capacity*sizeof(*directories->entries),
       directories->entries,directories->capacity*sizeof(*directories->entries))||
    ranges_overlap(w->candidate_inode_slots,inode_table->capacity*sizeof(*inode_table->slots),
       w->candidate_directory_entries,directories->capacity*sizeof(*directories->entries))||
    ranges_overlap(w->bitmap_image,w->bitmap_capacity,mount->allocator.bitmap,mount->allocator.bitmap_bytes))
  return NUS_FS_V3_FILE_PUBLISH_INVALID;
 result=verify_staged_extents(dev,mount,file_size,map_lba,map_blocks,
    w->extent_map_scratch,w->extent_map_scratch_capacity,
    w->extent_scratch,w->extent_capacity,&extent_count);
 if(result!=NUS_FS_V3_FILE_PUBLISH_OK)return result;
 if(durable->flush(durable->flush_context)!=0)return NUS_FS_V3_FILE_PUBLISH_JOURNAL;
 bitmap_bytes64=mount->layout.bitmap_blocks*(uint64_t)mount->layout.block_size;
 inode_bytes64=mount->layout.inode_table_blocks*(uint64_t)mount->layout.block_size;
 dir_bytes64=mount->layout.directory_blocks*(uint64_t)mount->layout.block_size;
 if(bitmap_bytes64>SIZE_MAX||inode_bytes64>SIZE_MAX||dir_bytes64>SIZE_MAX||
    bitmap_bytes64>w->bitmap_capacity||inode_bytes64>w->inode_capacity||
    dir_bytes64>w->directory_capacity||mount->layout.bitmap_bytes>SIZE_MAX||
    mount->layout.bitmap_bytes>mount->allocator.bitmap_bytes)
  return NUS_FS_V3_FILE_PUBLISH_CAPACITY;
 memcpy(w->candidate_inode_slots,inode_table->slots,
        inode_table->capacity*sizeof(*inode_table->slots));
 candidate_inodes=(nus_fs_inode_v2_table){w->candidate_inode_slots,
        inode_table->capacity,inode_table->count};
 memcpy(w->candidate_directory_entries,directories->entries,
        directories->capacity*sizeof(*directories->entries));
 candidate_dirs=(nus_fs_directory_table){w->candidate_directory_entries,
        directories->capacity,directories->count};
 inode.metadata=(nus_fs_metadata){new_number,file_size,created_ns,modified_ns,
        owner_id,group_id,permissions,1u,0u,NUS_FS_NODE_REGULAR};
 inode.extent_map_lba=map_lba; inode.extent_map_blocks=map_blocks;
 if(nus_fs_inode_v2_encode(&inode,w->inode_image,NUS_FS_INODE_V2_RECORD_BYTES)!=NUS_FS_INODE_V2_OK)
  return NUS_FS_V3_FILE_PUBLISH_METADATA;
 candidate_inodes.slots[free_slot].inode=inode;
 candidate_inodes.slots[free_slot].occupied=1;
 ++candidate_inodes.count;
 if(nus_fs_directory_insert(&candidate_dirs,parent_inode,new_number,name,name_length)!=NUS_FS_DIR_OK)
  return NUS_FS_V3_FILE_PUBLISH_DUPLICATE;
 if(nus_fs_inode_v2_table_encode(&candidate_inodes,mount->layout.inode_table_blocks,
       mount->layout.block_size,root_inode,w->inode_image,(size_t)inode_bytes64)!=NUS_FS_INODE_V2_IO_OK)
  return NUS_FS_V3_FILE_PUBLISH_METADATA;
 if(nus_fs_directory_record_v2_encode(&candidate_inodes,&candidate_dirs,
       w->directory_image,(size_t)dir_bytes64)!=NUS_FS_DIR_RECORD_OK)
  return NUS_FS_V3_FILE_PUBLISH_METADATA;
 memset(w->bitmap_image,0,(size_t)bitmap_bytes64);
 memcpy(w->bitmap_image,mount->allocator.bitmap,(size_t)mount->layout.bitmap_bytes);
 if(nus_fs_v3_metadata_commit_durable(durable,&mount->layout,
       w->bitmap_image,(size_t)bitmap_bytes64,
       w->inode_image,(size_t)inode_bytes64,
       w->directory_image,(size_t)dir_bytes64,
       w->payload_scratch,w->payload_capacity,
       w->journal_header_scratch,w->journal_header_capacity,sequence)!=NUS_FS_V3_METADATA_TX_OK) {
  mount->mounted=0;
  return NUS_FS_V3_FILE_PUBLISH_RECOVERY_REQUIRED;
 }
 memcpy(inode_table->slots,w->candidate_inode_slots,
        inode_table->capacity*sizeof(*inode_table->slots));
 inode_table->count=candidate_inodes.count;
 memcpy(directories->entries,w->candidate_directory_entries,
        directories->capacity*sizeof(*directories->entries));
 directories->count=candidate_dirs.count;
 *new_inode_out=new_number;
 return NUS_FS_V3_FILE_PUBLISH_OK;
}
