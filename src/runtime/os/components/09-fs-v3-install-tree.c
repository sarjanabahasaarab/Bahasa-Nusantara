#include "09-fs-v3-install-tree.h"
#include <string.h>
typedef struct {const void*ptr;size_t bytes;} tree_range;
static int overlaps(const void*a,size_t an,const void*b,size_t bn){
 uintptr_t aa=(uintptr_t)a,bb=(uintptr_t)b;
 if(an>UINTPTR_MAX-aa||bn>UINTPTR_MAX-bb)return 1;
 return aa<bb+bn&&bb<aa+an;
}
static int compare_path(const char*a,size_t an,const char*b,size_t bn){
 size_t n=an<bn?an:bn;int c=memcmp(a,b,n);
 if(c<0)return -1;
 if(c>0)return 1;
 return an<bn?-1:an>bn?1:0;
}
static int tree_workspace_aliases(
 const nus_fs_journal_durable_device*durable,const nus_fs_v3_mount*mount,
 const nus_fs_inode_v2_table*inodes,const nus_fs_directory_table*dirs,
 const nus_fs_v3_manifest_entry*entries,size_t entry_count,
 const nus_fs_v3_tree_install_workspace*w,
 const uint64_t*last_out,size_t*files_out,size_t*dirs_out,size_t*failure_out,
 nus_fs_stream_stage_result*stage_out,
 nus_fs_v3_file_publish_result*file_out,
 nus_fs_v3_file_publish_result*directory_out){
 const nus_block_device*dev=durable->device;
 const nus_fs_v3_stream_install_workspace*fw=w->file_workspace;
 const nus_fs_v3_file_publish_workspace*pw=fw->publish_workspace;
 size_t entry_bytes=entry_count*sizeof(*entries);
 size_t dir_bytes=w->directory_capacity*sizeof(*w->directories);
 size_t inode_bytes=inodes->capacity*sizeof(*inodes->slots);
 size_t live_dir_bytes=dirs->capacity*sizeof(*dirs->entries);
 size_t stage_extent_bytes=fw->stage_extent_capacity*sizeof(*fw->stage_extents);
 size_t publish_extent_bytes=pw->extent_capacity*sizeof(*pw->extent_scratch);
 size_t candidate_inode_bytes=pw->candidate_inode_capacity*sizeof(*pw->candidate_inode_slots);
 size_t candidate_dir_bytes=pw->candidate_directory_capacity*sizeof(*pw->candidate_directory_entries);
 tree_range work[16]={
  {w,sizeof(*w)},{w->directories,dir_bytes},
  {fw,sizeof(*fw)},{fw->stage_extents,stage_extent_bytes},
  {fw->stage_map_scratch,fw->stage_map_scratch_capacity},
  {fw->stage_block_scratch,fw->stage_block_scratch_capacity},
  {pw,sizeof(*pw)},{pw->bitmap_image,pw->bitmap_capacity},
  {pw->inode_image,pw->inode_capacity},{pw->directory_image,pw->directory_capacity},
  {pw->payload_scratch,pw->payload_capacity},
  {pw->journal_header_scratch,pw->journal_header_capacity},
  {pw->extent_map_scratch,pw->extent_map_scratch_capacity},
  {pw->extent_scratch,publish_extent_bytes},
  {pw->candidate_inode_slots,candidate_inode_bytes},
  {pw->candidate_directory_entries,candidate_dir_bytes}
 };
 tree_range controls[10]={
  {durable,sizeof(*durable)},{dev,sizeof(*dev)},{mount,sizeof(*mount)},
  {&mount->allocator,sizeof(mount->allocator)},
  {mount->allocator.bitmap,mount->allocator.bitmap_bytes},
  {inodes,sizeof(*inodes)},{inodes->slots,inode_bytes},
  {dirs,sizeof(*dirs)},{dirs->entries,live_dir_bytes},
  {entries,entry_bytes}
 };
 tree_range outputs[7]={
  {last_out,sizeof(*last_out)},{files_out,sizeof(*files_out)},
  {dirs_out,sizeof(*dirs_out)},{failure_out,sizeof(*failure_out)},
  {stage_out,sizeof(*stage_out)},{file_out,sizeof(*file_out)},
  {directory_out,sizeof(*directory_out)}
 };
 for(size_t i=0;i<16u;++i){
  if(!work[i].ptr&&work[i].bytes)return 1;
  for(size_t j=0;j<10u;++j)
   if(overlaps(work[i].ptr,work[i].bytes,controls[j].ptr,controls[j].bytes))return 1;
  for(size_t j=0;j<i;++j)
   if(overlaps(work[i].ptr,work[i].bytes,work[j].ptr,work[j].bytes))return 1;
 }
 for(size_t i=0;i<7u;++i){
  for(size_t j=0;j<10u;++j)
   if(overlaps(outputs[i].ptr,outputs[i].bytes,controls[j].ptr,controls[j].bytes))return 1;
  for(size_t j=0;j<16u;++j)
   if(overlaps(outputs[i].ptr,outputs[i].bytes,work[j].ptr,work[j].bytes))return 1;
  for(size_t j=0;j<i;++j)
   if(overlaps(outputs[i].ptr,outputs[i].bytes,outputs[j].ptr,outputs[j].bytes))return 1;
 }
 for(size_t i=0;i<entry_count;++i){
  if(!entries[i].path)return 1;
  for(size_t j=0;j<16u;++j)
   if(overlaps(entries[i].path,entries[i].path_length,work[j].ptr,work[j].bytes))return 1;
  for(size_t j=0;j<7u;++j)
   if(overlaps(entries[i].path,entries[i].path_length,outputs[j].ptr,outputs[j].bytes))return 1;
 }
 return 0;
}
static int valid_component(const char*p,size_t n){
 if(!p||n==0u||n>NUS_FS_NAME_MAX||
    (n==1u&&p[0]=='.')||(n==2u&&p[0]=='.'&&p[1]=='.'))return 0;
 for(size_t i=0;i<n;++i){
  unsigned char ch=(unsigned char)p[i];
  if(!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||
       (ch>='0'&&ch<='9')||ch=='.'||ch=='_'||ch=='-'))return 0;
 }
 return 1;
}
static int valid_path(const char*p,size_t n){
 size_t start=0u;
 if(!p||n==0u||n>4096u||p[0]=='/'||p[n-1u]=='/'||
    memchr(p,'\\',n)||memchr(p,':',n)||memchr(p,'\0',n))return 0;
 for(size_t i=0;i<=n;++i)if(i==n||p[i]=='/'){
  if(!valid_component(p+start,i-start))return 0;
  start=i+1u;
 }
 return 1;
}
static size_t parent_length(const char*p,size_t n){
 for(size_t i=n;i>0u;--i)if(p[i-1u]=='/')return i-1u;
 return 0u;
}
static const char *base_name(const char*p,size_t n,size_t parent_len,size_t*name_len){
 size_t start=parent_len?parent_len+1u:0u;
 *name_len=n-start;return p+start;
}
static size_t find_directory(const nus_fs_v3_directory_binding*d,size_t count,
 const char*path,size_t length){
 size_t lo=0u,hi=count;
 while(lo<hi){
  size_t mid=lo+(hi-lo)/2u;
  int c=compare_path(d[mid].path,d[mid].path_length,path,length);
  if(c<0)lo=mid+1u;else hi=mid;
 }
 return lo<count&&compare_path(d[lo].path,d[lo].path_length,path,length)==0?lo:SIZE_MAX;
}
nus_fs_v3_tree_install_result nus_fs_v3_install_manifest_tree(
 const nus_fs_journal_durable_device*durable,nus_fs_v3_mount*mount,
 nus_fs_inode_v2_table*inode_table,nus_fs_directory_table*dirs,uint64_t root_inode,
 const nus_fs_v3_manifest_entry*entries,size_t entry_count,
 nus_fs_v3_source_open_fn source_open,nus_fs_source_read_at_fn source_read_at,
 nus_fs_v3_source_close_fn source_close,void*source_context,
 uint64_t timestamp_ns,uint32_t owner_id,uint32_t group_id,uint64_t last_sequence,
 nus_fs_v3_tree_install_workspace*w,uint64_t*last_sequence_out,
 size_t*files_installed_out,size_t*directories_installed_out,size_t*failure_index_out,
 nus_fs_stream_stage_result*stage_error_out,
 nus_fs_v3_file_publish_result*file_publish_error_out,
 nus_fs_v3_file_publish_result*directory_publish_error_out){
 size_t directory_count=0u,files=0u,dirs_done=0u;
 uint64_t sequence=last_sequence;
 if(!durable||!durable->device||!mount||!mount->mounted||!inode_table||!inode_table->slots||!inode_table->capacity||!dirs||!dirs->entries||!dirs->capacity||!root_inode||
    (!entries&&entry_count)||entry_count>NUS_FS_V3_INSTALL_TREE_MAX_ENTRIES||
    !w||!w->directories||!w->file_workspace||!last_sequence_out||
    !files_installed_out||!directories_installed_out||!failure_index_out||
    !stage_error_out||!file_publish_error_out||!directory_publish_error_out||
    (entry_count&&(!source_open||!source_read_at||!source_close))||
    (entry_count>UINT64_MAX-last_sequence))
  return NUS_FS_V3_TREE_INSTALL_INVALID;
 if(entry_count>SIZE_MAX/sizeof(*entries)||
    w->directory_capacity>SIZE_MAX/sizeof(*w->directories)||
    inode_table->capacity>SIZE_MAX/sizeof(*inode_table->slots)||
    dirs->capacity>SIZE_MAX/sizeof(*dirs->entries))
  return NUS_FS_V3_TREE_INSTALL_CAPACITY;
 if(w->directory_capacity<entry_count||
    !w->file_workspace->publish_workspace||
    w->file_workspace->stage_extent_capacity>SIZE_MAX/sizeof(*w->file_workspace->stage_extents)||
    w->file_workspace->publish_workspace->extent_capacity>SIZE_MAX/sizeof(*w->file_workspace->publish_workspace->extent_scratch)||
    w->file_workspace->publish_workspace->candidate_inode_capacity>SIZE_MAX/sizeof(*w->file_workspace->publish_workspace->candidate_inode_slots)||
    w->file_workspace->publish_workspace->candidate_directory_capacity>SIZE_MAX/sizeof(*w->file_workspace->publish_workspace->candidate_directory_entries)||
    tree_workspace_aliases(durable,mount,inode_table,dirs,entries,entry_count,w,
      last_sequence_out,files_installed_out,directories_installed_out,failure_index_out,
      stage_error_out,file_publish_error_out,directory_publish_error_out))
  return NUS_FS_V3_TREE_INSTALL_INVALID;
 *last_sequence_out=last_sequence;*files_installed_out=0u;
 *directories_installed_out=0u;*failure_index_out=SIZE_MAX;
 *stage_error_out=NUS_FS_STREAM_STAGE_OK;
 *file_publish_error_out=NUS_FS_V3_FILE_PUBLISH_OK;
 *directory_publish_error_out=NUS_FS_V3_FILE_PUBLISH_OK;

 /* Complete preflight before the first write: ordering, names, parents and types. */
 for(size_t i=0;i<entry_count;++i){
  const nus_fs_v3_manifest_entry*e=&entries[i];
  if(!valid_path(e->path,e->path_length)||
     (i&&compare_path(entries[i-1u].path,entries[i-1u].path_length,
                      e->path,e->path_length)>=0))
   return NUS_FS_V3_TREE_INSTALL_MANIFEST_INVALID;
  size_t p_len=parent_length(e->path,e->path_length),n_len=0u;
  (void)base_name(e->path,e->path_length,p_len,&n_len);
  if(e->kind==NUS_FS_V3_MANIFEST_DIRECTORY){
   if(e->size!=0u||e->mode!=0755u)return NUS_FS_V3_TREE_INSTALL_MANIFEST_INVALID;
   if(directory_count>=w->directory_capacity)return NUS_FS_V3_TREE_INSTALL_CAPACITY;
   w->directories[directory_count++]=(nus_fs_v3_directory_binding){e->path,e->path_length,0u};
  }else if(e->kind==NUS_FS_V3_MANIFEST_REGULAR_FILE){
   if(e->mode!=0644u&&e->mode!=0755u)
    return NUS_FS_V3_TREE_INSTALL_MANIFEST_INVALID;
  }else return NUS_FS_V3_TREE_INSTALL_MANIFEST_INVALID;
 }
 for(size_t i=0;i<entry_count;++i){
  size_t p_len=parent_length(entries[i].path,entries[i].path_length);
  if(p_len){
   size_t parent=find_directory(w->directories,directory_count,entries[i].path,p_len);
   if(parent==SIZE_MAX||compare_path(w->directories[parent].path,
      w->directories[parent].path_length,entries[i].path,entries[i].path_length)>=0)
    return NUS_FS_V3_TREE_INSTALL_PARENT_MISSING;
  }
 }

 /* Install in the signed manifest's parent-before-child lexical order. */
 for(size_t i=0;i<entry_count;++i){
  const nus_fs_v3_manifest_entry*e=&entries[i];
  size_t p_len=parent_length(e->path,e->path_length),name_len=0u;
  const char*name=base_name(e->path,e->path_length,p_len,&name_len);
  uint64_t parent_inode=root_inode;
  if(p_len){
   size_t parent=find_directory(w->directories,directory_count,e->path,p_len);
   if(parent==SIZE_MAX||w->directories[parent].inode_number==0u){
    *failure_index_out=i;return NUS_FS_V3_TREE_INSTALL_PARENT_MISSING;
   }
   parent_inode=w->directories[parent].inode_number;
  }
  if(sequence==UINT64_MAX){*failure_index_out=i;return NUS_FS_V3_TREE_INSTALL_INVALID;}
  if(e->kind==NUS_FS_V3_MANIFEST_DIRECTORY){
   uint64_t new_inode=0u;
   nus_fs_v3_file_publish_result result=nus_fs_v3_publish_empty_directory(
    durable,mount,inode_table,dirs,root_inode,parent_inode,name,name_len,
    timestamp_ns,timestamp_ns,owner_id,group_id,e->mode,sequence,sequence+1u,
    w->file_workspace->publish_workspace,&new_inode);
   *directory_publish_error_out=result;
   if(result!=NUS_FS_V3_FILE_PUBLISH_OK){
    *failure_index_out=i;
    return !mount->mounted||result==NUS_FS_V3_FILE_PUBLISH_RECOVERY_REQUIRED?
      NUS_FS_V3_TREE_INSTALL_RECOVERY_REQUIRED:NUS_FS_V3_TREE_INSTALL_DIRECTORY;
   }
   size_t map_index=find_directory(w->directories,directory_count,e->path,e->path_length);
   if(map_index==SIZE_MAX){mount->mounted=0;*failure_index_out=i;return NUS_FS_V3_TREE_INSTALL_RECOVERY_REQUIRED;}
   w->directories[map_index].inode_number=new_inode;
   ++dirs_done;++sequence;*last_sequence_out=sequence;
   *directories_installed_out=dirs_done;
  }else{
   void*source=0;uint64_t source_size=0u;
   if(source_open(source_context,e->path,e->path_length,&source,&source_size)!=0||
      source_size!=e->size){
    if(source)source_close(source_context,source);
    *failure_index_out=i;return NUS_FS_V3_TREE_INSTALL_SOURCE;
   }
   nus_fs_stream_stage_result stage_error=NUS_FS_STREAM_STAGE_OK;
   nus_fs_v3_file_publish_result publish_error=NUS_FS_V3_FILE_PUBLISH_OK;
   uint64_t new_inode=0u;
   nus_fs_v3_stream_install_result result=nus_fs_v3_install_regular_file_stream(
    durable,mount,inode_table,dirs,root_inode,parent_inode,name,name_len,
    e->size,timestamp_ns,timestamp_ns,owner_id,group_id,e->mode,
    source_read_at,source,e->sha256,sequence,sequence+1u,
    w->file_workspace,&new_inode,&stage_error,&publish_error);
   source_close(source_context,source);
   *stage_error_out=stage_error;*file_publish_error_out=publish_error;
   if(result!=NUS_FS_V3_STREAM_INSTALL_OK){
    *failure_index_out=i;
    return !mount->mounted||result==NUS_FS_V3_STREAM_INSTALL_RECOVERY_REQUIRED?
      NUS_FS_V3_TREE_INSTALL_RECOVERY_REQUIRED:NUS_FS_V3_TREE_INSTALL_FILE;
   }
   ++files;++sequence;*last_sequence_out=sequence;
   *files_installed_out=files;
  }
 }
 *files_installed_out=files;*directories_installed_out=dirs_done;
 return NUS_FS_V3_TREE_INSTALL_OK;
}
