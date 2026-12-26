#include "09-fs-v3-install-file-stream.h"
#include <string.h>
typedef struct {const void*ptr;size_t bytes;} memory_range;
static int overlaps(const void*a,size_t an,const void*b,size_t bn){
 uintptr_t aa=(uintptr_t)a,bb=(uintptr_t)b;
 if(an>UINTPTR_MAX-aa||bn>UINTPTR_MAX-bb)return 1;
 return aa<bb+bn&&bb<aa+an;
}
static int release_stage(nus_fs_v3_mount*mount,const nus_fs_data_extent*extents,
 size_t count,uint64_t map_lba,uint64_t map_blocks){
 int ok=1;
 for(size_t i=0;i<count;++i)for(uint64_t j=0;j<extents[i].block_count;++j)
  if(nus_fs_block_release(&mount->allocator,extents[i].physical_lba+j)!=NUS_FS_BITMAP_OK)ok=0;
 for(uint64_t i=0;i<map_blocks;++i)
  if(nus_fs_block_release(&mount->allocator,map_lba+i)!=NUS_FS_BITMAP_OK)ok=0;
 return ok;
}
static int workspaces_overlap(const nus_fs_v3_stream_install_workspace*w){
 const nus_fs_v3_file_publish_workspace*p=w->publish_workspace;
 if(!p||w->stage_extent_capacity>SIZE_MAX/sizeof(*w->stage_extents)||
    p->extent_capacity>SIZE_MAX/sizeof(*p->extent_scratch)||
    p->candidate_inode_capacity>SIZE_MAX/sizeof(*p->candidate_inode_slots)||
    p->candidate_directory_capacity>SIZE_MAX/sizeof(*p->candidate_directory_entries))return 1;
 memory_range stage[4]={
  {w,sizeof(*w)},
  {w->stage_extents,w->stage_extent_capacity*sizeof(*w->stage_extents)},
  {w->stage_map_scratch,w->stage_map_scratch_capacity},
  {w->stage_block_scratch,w->stage_block_scratch_capacity}
 };
 memory_range publish[10]={
  {p,sizeof(*p)},
  {p->bitmap_image,p->bitmap_capacity},
  {p->inode_image,p->inode_capacity},
  {p->directory_image,p->directory_capacity},
  {p->payload_scratch,p->payload_capacity},
  {p->journal_header_scratch,p->journal_header_capacity},
  {p->extent_map_scratch,p->extent_map_scratch_capacity},
  {p->extent_scratch,p->extent_capacity*sizeof(*p->extent_scratch)},
  {p->candidate_inode_slots,p->candidate_inode_capacity*sizeof(*p->candidate_inode_slots)},
  {p->candidate_directory_entries,p->candidate_directory_capacity*sizeof(*p->candidate_directory_entries)}
 };
 for(size_t i=0;i<4u;++i){
  if(!stage[i].ptr&&stage[i].bytes)return 1;
  for(size_t j=0;j<10u;++j)
   if(overlaps(stage[i].ptr,stage[i].bytes,publish[j].ptr,publish[j].bytes))return 1;
  for(size_t j=0;j<i;++j)
   if(overlaps(stage[i].ptr,stage[i].bytes,stage[j].ptr,stage[j].bytes))return 1;
 }
 for(size_t i=0;i<10u;++i)
  for(size_t j=0;j<i;++j)
   if(overlaps(publish[i].ptr,publish[i].bytes,publish[j].ptr,publish[j].bytes))return 1;
 return 0;
}
nus_fs_v3_stream_install_result nus_fs_v3_install_regular_file_stream(
 const nus_fs_journal_durable_device*durable,nus_fs_v3_mount*mount,
 nus_fs_inode_v2_table*inode_table,nus_fs_directory_table*directories,
 uint64_t root_inode,uint64_t parent_inode,const char*name,size_t name_length,
 uint64_t file_size,uint64_t created_ns,uint64_t modified_ns,
 uint32_t owner_id,uint32_t group_id,uint32_t permissions,
 nus_fs_source_read_at_fn read_at,void*source_context,const uint8_t expected_sha256[32],
 uint64_t last_sequence,uint64_t sequence,
 nus_fs_v3_stream_install_workspace*w,uint64_t*new_inode_out,
 nus_fs_stream_stage_result*stage_error_out,
 nus_fs_v3_file_publish_result*publish_error_out){
 const nus_block_device *dev;
 uint64_t map_lba=0u,map_blocks=0u,data_written=0u;
 size_t extent_count=0u;
 nus_fs_stream_stage_result staged;
 nus_fs_v3_file_publish_result published;
 if(!durable||!mount||!mount->mounted||!inode_table||!inode_table->slots||!inode_table->capacity||!directories||!directories->entries||!directories->capacity||
    !name||!name_length||!expected_sha256||!w||!w->stage_extents||
    !w->stage_extent_capacity||!w->stage_map_scratch||!w->stage_block_scratch||
    !w->publish_workspace||!new_inode_out||!stage_error_out||!publish_error_out||
    (file_size!=0u&&!read_at)||!sequence||sequence<=last_sequence)
  return NUS_FS_V3_STREAM_INSTALL_INVALID;
 dev=durable->device;
 if(!dev||!dev->block_size||inode_table->capacity>SIZE_MAX/sizeof(*inode_table->slots)||
    directories->capacity>SIZE_MAX/sizeof(*directories->entries)||workspaces_overlap(w))return NUS_FS_V3_STREAM_INSTALL_INVALID;
 {
  memory_range controls[9]={
   {durable,sizeof(*durable)},{dev,sizeof(*dev)},{mount,sizeof(*mount)},
   {&mount->allocator,sizeof(mount->allocator)},
   {mount->allocator.bitmap,mount->allocator.bitmap_bytes},
   {inode_table,sizeof(*inode_table)},
   {inode_table->slots,inode_table->capacity*sizeof(*inode_table->slots)},
   {directories,sizeof(*directories)},
   {directories->entries,directories->capacity*sizeof(*directories->entries)}
  };
  memory_range stage[4]={
   {w,sizeof(*w)},
   {w->stage_extents,w->stage_extent_capacity*sizeof(*w->stage_extents)},
   {w->stage_map_scratch,w->stage_map_scratch_capacity},
   {w->stage_block_scratch,w->stage_block_scratch_capacity}
  };
  memory_range outputs[3]={
   {new_inode_out,sizeof(*new_inode_out)},
   {stage_error_out,sizeof(*stage_error_out)},
   {publish_error_out,sizeof(*publish_error_out)}
  };
  for(size_t i=0;i<4u;++i)for(size_t j=0;j<9u;++j)
   if(overlaps(stage[i].ptr,stage[i].bytes,controls[j].ptr,controls[j].bytes))
    return NUS_FS_V3_STREAM_INSTALL_INVALID;
  for(size_t i=0;i<3u;++i)for(size_t j=0;j<9u;++j)
   if(overlaps(outputs[i].ptr,outputs[i].bytes,controls[j].ptr,controls[j].bytes))
    return NUS_FS_V3_STREAM_INSTALL_INVALID;
  for(size_t j=0;j<9u;++j)
   if(overlaps(w->publish_workspace,sizeof(*w->publish_workspace),
       controls[j].ptr,controls[j].bytes))return NUS_FS_V3_STREAM_INSTALL_INVALID;
  if(overlaps(name,name_length,mount,sizeof(*mount))||
     overlaps(expected_sha256,32u,mount,sizeof(*mount))||
     overlaps(name,name_length,durable,sizeof(*durable))||
     overlaps(expected_sha256,32u,durable,sizeof(*durable)))
   return NUS_FS_V3_STREAM_INSTALL_INVALID;
 }
 if(overlaps(name,name_length,w,sizeof(*w))||
    overlaps(expected_sha256,32u,w,sizeof(*w))||
    overlaps(new_inode_out,sizeof(*new_inode_out),w->stage_extents,w->stage_extent_capacity*sizeof(*w->stage_extents))||
    overlaps(new_inode_out,sizeof(*new_inode_out),w->stage_map_scratch,w->stage_map_scratch_capacity)||
    overlaps(new_inode_out,sizeof(*new_inode_out),w->stage_block_scratch,w->stage_block_scratch_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->stage_extents,w->stage_extent_capacity*sizeof(*w->stage_extents))||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->stage_map_scratch,w->stage_map_scratch_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->stage_block_scratch,w->stage_block_scratch_capacity)||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->stage_extents,w->stage_extent_capacity*sizeof(*w->stage_extents))||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->stage_map_scratch,w->stage_map_scratch_capacity)||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->stage_block_scratch,w->stage_block_scratch_capacity)||
    overlaps(name,name_length,w->stage_extents,w->stage_extent_capacity*sizeof(*w->stage_extents))||
    overlaps(name,name_length,w->stage_map_scratch,w->stage_map_scratch_capacity)||
    overlaps(name,name_length,w->stage_block_scratch,w->stage_block_scratch_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w,sizeof(*w))||
    overlaps(publish_error_out,sizeof(*publish_error_out),w,sizeof(*w))||
    overlaps(new_inode_out,sizeof(*new_inode_out),w,sizeof(*w))||
    overlaps(name,name_length,w->publish_workspace,sizeof(*w->publish_workspace))||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace,sizeof(*w->publish_workspace))||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace,sizeof(*w->publish_workspace))||
    overlaps(new_inode_out,sizeof(*new_inode_out),w->publish_workspace,sizeof(*w->publish_workspace))||
    overlaps(name,name_length,w->publish_workspace->bitmap_image,w->publish_workspace->bitmap_capacity)||
    overlaps(name,name_length,w->publish_workspace->inode_image,w->publish_workspace->inode_capacity)||
    overlaps(name,name_length,w->publish_workspace->directory_image,w->publish_workspace->directory_capacity)||
    overlaps(name,name_length,w->publish_workspace->payload_scratch,w->publish_workspace->payload_capacity)||
    overlaps(name,name_length,w->publish_workspace->journal_header_scratch,w->publish_workspace->journal_header_capacity)||
    overlaps(name,name_length,w->publish_workspace->extent_map_scratch,w->publish_workspace->extent_map_scratch_capacity)||
    overlaps(name,name_length,w->publish_workspace->extent_scratch,w->publish_workspace->extent_capacity*sizeof(*w->publish_workspace->extent_scratch))||
    overlaps(name,name_length,w->publish_workspace->candidate_inode_slots,w->publish_workspace->candidate_inode_capacity*sizeof(*w->publish_workspace->candidate_inode_slots))||
    overlaps(name,name_length,w->publish_workspace->candidate_directory_entries,w->publish_workspace->candidate_directory_capacity*sizeof(*w->publish_workspace->candidate_directory_entries))||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->bitmap_image,w->publish_workspace->bitmap_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->inode_image,w->publish_workspace->inode_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->directory_image,w->publish_workspace->directory_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->payload_scratch,w->publish_workspace->payload_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->journal_header_scratch,w->publish_workspace->journal_header_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->extent_map_scratch,w->publish_workspace->extent_map_scratch_capacity)||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->extent_scratch,w->publish_workspace->extent_capacity*sizeof(*w->publish_workspace->extent_scratch))||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->candidate_inode_slots,w->publish_workspace->candidate_inode_capacity*sizeof(*w->publish_workspace->candidate_inode_slots))||
    overlaps(stage_error_out,sizeof(*stage_error_out),w->publish_workspace->candidate_directory_entries,w->publish_workspace->candidate_directory_capacity*sizeof(*w->publish_workspace->candidate_directory_entries))||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->bitmap_image,w->publish_workspace->bitmap_capacity)||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->inode_image,w->publish_workspace->inode_capacity)||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->directory_image,w->publish_workspace->directory_capacity)||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->payload_scratch,w->publish_workspace->payload_capacity)||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->journal_header_scratch,w->publish_workspace->journal_header_capacity)||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->extent_map_scratch,w->publish_workspace->extent_map_scratch_capacity)||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->extent_scratch,w->publish_workspace->extent_capacity*sizeof(*w->publish_workspace->extent_scratch))||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->candidate_inode_slots,w->publish_workspace->candidate_inode_capacity*sizeof(*w->publish_workspace->candidate_inode_slots))||
    overlaps(publish_error_out,sizeof(*publish_error_out),w->publish_workspace->candidate_directory_entries,w->publish_workspace->candidate_directory_capacity*sizeof(*w->publish_workspace->candidate_directory_entries))||
    overlaps(new_inode_out,sizeof(*new_inode_out),stage_error_out,sizeof(*stage_error_out))||
    overlaps(new_inode_out,sizeof(*new_inode_out),publish_error_out,sizeof(*publish_error_out))||
    overlaps(stage_error_out,sizeof(*stage_error_out),publish_error_out,sizeof(*publish_error_out))||
    overlaps(new_inode_out,sizeof(*new_inode_out),name,name_length)||
    overlaps(stage_error_out,sizeof(*stage_error_out),name,name_length)||
    overlaps(publish_error_out,sizeof(*publish_error_out),name,name_length)||
    overlaps(new_inode_out,sizeof(*new_inode_out),expected_sha256,32u)||
    overlaps(stage_error_out,sizeof(*stage_error_out),expected_sha256,32u)||
    overlaps(publish_error_out,sizeof(*publish_error_out),expected_sha256,32u))
  return NUS_FS_V3_STREAM_INSTALL_INVALID;
 *stage_error_out=NUS_FS_STREAM_STAGE_OK;
 *publish_error_out=NUS_FS_V3_FILE_PUBLISH_OK;
 staged=nus_fs_file_stage_durable_stream(durable,&mount->allocator,
   mount->layout.data_start,read_at,source_context,file_size,expected_sha256,
   w->stage_extents,w->stage_extent_capacity,
   w->stage_map_scratch,w->stage_map_scratch_capacity,
   w->stage_block_scratch,w->stage_block_scratch_capacity,
   &map_lba,&map_blocks,&extent_count,&data_written);
 *stage_error_out=staged;
 if(staged!=NUS_FS_STREAM_STAGE_OK){
  if(staged==NUS_FS_STREAM_STAGE_ROLLBACK)mount->mounted=0;
  return staged==NUS_FS_STREAM_STAGE_ROLLBACK?
    NUS_FS_V3_STREAM_INSTALL_ROLLBACK_FAILED:NUS_FS_V3_STREAM_INSTALL_STAGE_FAILED;
 }
 if(data_written!=(file_size/dev->block_size+((file_size%dev->block_size)!=0u))){
  if(!release_stage(mount,w->stage_extents,extent_count,map_lba,map_blocks)){
   mount->mounted=0;return NUS_FS_V3_STREAM_INSTALL_ROLLBACK_FAILED;
  }
  return NUS_FS_V3_STREAM_INSTALL_STAGE_FAILED;
 }
 published=nus_fs_v3_publish_staged_regular_file(durable,mount,inode_table,directories,
   root_inode,parent_inode,name,name_length,file_size,created_ns,modified_ns,
   owner_id,group_id,permissions,map_lba,map_blocks,last_sequence,sequence,
   w->publish_workspace,new_inode_out);
 *publish_error_out=published;
 if(published==NUS_FS_V3_FILE_PUBLISH_OK)return NUS_FS_V3_STREAM_INSTALL_OK;
 if(!mount->mounted||published==NUS_FS_V3_FILE_PUBLISH_RECOVERY_REQUIRED)
  return NUS_FS_V3_STREAM_INSTALL_RECOVERY_REQUIRED;
 if(!release_stage(mount,w->stage_extents,extent_count,map_lba,map_blocks)){
  mount->mounted=0;return NUS_FS_V3_STREAM_INSTALL_ROLLBACK_FAILED;
 }
 return NUS_FS_V3_STREAM_INSTALL_PUBLISH_FAILED;
}
