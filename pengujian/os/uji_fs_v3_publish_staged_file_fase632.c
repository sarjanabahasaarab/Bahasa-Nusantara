#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-v3-formatter.h"
#include "09-fs-v3-file-publish.h"
#include "09-fs-mount-v3.h"
#include "09-extent-map-io.h"
#include "09-sha256.h"
#include "09-fs-v3-install-file-stream.h"
#include "09-fs-v3-install-tree.h"

#define BS 512u
#define NB 256u
#define JOURNAL_BLOCKS 20u
#define BITMAP_BYTES ((NB+7u)/8u)
#define INODE_BYTES (2u*BS)
#define DIRECTORY_BYTES (11u*BS)
#define PAYLOAD_BYTES (14u*BS)
#define JOURNAL_BYTES (JOURNAL_BLOCKS*BS)
typedef struct { uint8_t bytes[NB*BS]; unsigned writes,flushes; int fail_write; uint64_t fail_lba; } mock_disk;
typedef struct { const uint8_t *bytes; size_t size; } memory_source;
typedef struct { const char *path; memory_source *source; } source_registry;
static int read_memory_source(void*p,uint64_t offset,void*buffer,size_t requested,size_t*read_bytes){memory_source*s=p;if(!s||!read_bytes||offset>s->size||requested>s->size-(size_t)offset)return -1;memcpy(buffer,s->bytes+(size_t)offset,requested);*read_bytes=requested;return 0;}
static int open_memory_source(void*p,const char*path,size_t path_length,void**source,uint64_t*size){source_registry*r=p;if(!r||!path||!source||!size||strlen(r->path)!=path_length||memcmp(r->path,path,path_length)!=0)return -1;*source=r->source;*size=r->source->size;return 0;}
static void close_memory_source(void*p,void*source){(void)p;(void)source;}
static void sha256_bytes(const void*data,size_t length,uint8_t digest[32]){nus_sha256_context c;nus_sha256_init(&c);assert(nus_sha256_update(&c,data,length)==0);assert(nus_sha256_final(&c,digest)==0);}
static int rd(void*p,uint64_t l,uint64_t n,void*b){mock_disk*d=p;if(l>NB||n>NB-l)return -1;memcpy(b,d->bytes+(size_t)l*BS,(size_t)n*BS);return 0;}
static int wr(void*p,uint64_t l,uint64_t n,const void*b){mock_disk*d=p;if(l>NB||n>NB-l)return -1;if(d->fail_write&&l==d->fail_lba)return -1;memcpy(d->bytes+(size_t)l*BS,b,(size_t)n*BS);d->writes++;return 0;}
static int fl(void*p){((mock_disk*)p)->flushes++;return 0;}

int main(void){
 mock_disk disk;memset(&disk,0,sizeof disk);
 nus_block_device dev={&disk,NB,BS,rd,wr};
 nus_fs_journal_durable_device durable={&dev,&disk,fl};
 nus_fs_v3_format_layout layout;
 nus_fs_v3_format_target target={2048u,NB,BS,{0}};
 nus_fs_v3_format_authorization auth={2048u,NB,BS,{0},NUS_FS_V3_FORMAT_CONFIRMATION};
 uint8_t fmt_bitmap[BS],fmt_inode[INODE_BYTES],fmt_dir[DIRECTORY_BYTES];
 uint8_t fmt_payload[PAYLOAD_BYTES],fmt_journal[BS],fmt_super[BS];
 nus_fs_v3_format_workspace fmt={fmt_bitmap,sizeof fmt_bitmap,fmt_inode,sizeof fmt_inode,
  fmt_dir,sizeof fmt_dir,fmt_payload,sizeof fmt_payload,fmt_journal,sizeof fmt_journal,
  fmt_super,sizeof fmt_super};
 assert(nus_fs_v3_format_plan_create(NB,BS,2u,JOURNAL_BLOCKS,1u,&layout)==NUS_FS_V3_PLAN_OK);
 for(size_t i=0;i<sizeof target.device_identity;i++)target.device_identity[i]=(uint8_t)(i+1u);
 memcpy(auth.confirmed_device_identity,target.device_identity,sizeof target.device_identity);
 assert(nus_fs_format_v3_durable(&durable,&target,&auth,&layout,&fmt)==NUS_FS_V3_FORMAT_OK);

 nus_fs_v3_mount mounted={0};
 nus_fs_inode_v2_slot live_slots[INODE_BYTES/80u],candidate_slots[INODE_BYTES/80u];
 nus_fs_inode_v2_table inodes={live_slots,INODE_BYTES/80u,0u};
 nus_fs_directory_entry live_dirs[64],candidate_dirs[64];
 nus_fs_directory_table dirs={live_dirs,64u,0u};
 uint8_t journal_payload[JOURNAL_BYTES],journal_header[BS],bitmap[BITMAP_BYTES];
 uint8_t io[BS],inode_io[INODE_BYTES],dir_io[DIRECTORY_BYTES],map_io[BS],claim[BITMAP_BYTES];
 nus_fs_data_extent mount_extents[4];uint64_t replayed=99u;
 assert(nus_fs_directory_table_init(&dirs,live_dirs,64u)==NUS_FS_DIR_OK);
 assert(nus_fs_mount_v3_durable(&durable,journal_payload,sizeof journal_payload,
  journal_header,sizeof journal_header,bitmap,sizeof bitmap,io,sizeof io,
  inode_io,sizeof inode_io,dir_io,sizeof dir_io,map_io,sizeof map_io,
  mount_extents,4u,claim,sizeof claim,&mounted,&inodes,candidate_slots,
  INODE_BYTES/80u,&dirs,candidate_dirs,64u,&replayed)==NUS_FS_V3_MOUNT_OK);
 assert(mounted.mounted&&inodes.count==1u&&dirs.count==0u);
 /* Candidate images and arrays must be private and disjoint from live state. */
 uint8_t publish_bitmap[BS],publish_inode[INODE_BYTES],publish_dir[DIRECTORY_BYTES];
 uint8_t publish_payload[PAYLOAD_BYTES],publish_journal[BS],publish_map[BS];
 nus_fs_data_extent publish_extents[4];
 nus_fs_inode_v2_slot publish_candidate_inodes[INODE_BYTES/80u];
 nus_fs_directory_entry publish_candidate_dirs[64];
 nus_fs_v3_file_publish_workspace w={
  publish_bitmap,sizeof publish_bitmap,publish_inode,sizeof publish_inode,
  publish_dir,sizeof publish_dir,publish_payload,sizeof publish_payload,
  publish_journal,sizeof publish_journal,publish_map,sizeof publish_map,
  publish_extents,4u,publish_candidate_inodes,INODE_BYTES/80u,
  publish_candidate_dirs,64u
 };

 /* Install the signed manifest's nested directory and file through the tree API. */
 const uint8_t file_data[]={'N','U','S','\n','A'};
 memory_source source={file_data,sizeof file_data};
 source_registry registry={"boot/kernel.bin",&source};
 uint8_t expected_digest[32],stage_map_scratch[BS],stage_block_scratch[BS];
 nus_fs_data_extent stage_extents[4];
 sha256_bytes(file_data,sizeof file_data,expected_digest);
 nus_fs_v3_stream_install_workspace stream_workspace={
  stage_extents,4u,stage_map_scratch,sizeof stage_map_scratch,
  stage_block_scratch,sizeof stage_block_scratch,&w
 };
 nus_fs_v3_manifest_entry manifest[2]={
  {"boot",4u,NUS_FS_V3_MANIFEST_DIRECTORY,0u,0755u,{0}},
  {"boot/kernel.bin",15u,NUS_FS_V3_MANIFEST_REGULAR_FILE,sizeof file_data,0644u,{0}}
 };
 memcpy(manifest[1].sha256,expected_digest,sizeof expected_digest);
 nus_fs_v3_directory_binding directory_bindings[2];
 nus_fs_v3_tree_install_workspace tree_workspace={directory_bindings,2u,&stream_workspace};

 /* Invalid manifest topology/order must be rejected before the first disk write. */
 {
  const nus_fs_v3_manifest_entry missing_parent[]={
   {"missing/kernel.bin",18u,NUS_FS_V3_MANIFEST_REGULAR_FILE,sizeof file_data,0644u,{0}}
  };
  unsigned writes_before=disk.writes;
  uint64_t out_sequence=0u;
  size_t out_files=0u,out_directories=0u,out_failure=SIZE_MAX;
  nus_fs_stream_stage_result out_stage=NUS_FS_STREAM_STAGE_INVALID;
  nus_fs_v3_file_publish_result out_file=NUS_FS_V3_FILE_PUBLISH_INVALID;
  nus_fs_v3_file_publish_result out_directory=NUS_FS_V3_FILE_PUBLISH_INVALID;
  assert(nus_fs_v3_install_manifest_tree(&durable,&mounted,&inodes,&dirs,1u,
   missing_parent,1u,open_memory_source,read_memory_source,close_memory_source,&registry,
   10u,1000u,1000u,0u,&tree_workspace,&out_sequence,&out_files,&out_directories,
   &out_failure,&out_stage,&out_file,&out_directory)==NUS_FS_V3_TREE_INSTALL_PARENT_MISSING);
  assert(disk.writes==writes_before&&mounted.mounted);
  assert(out_sequence==0u&&out_files==0u&&out_directories==0u&&out_failure==SIZE_MAX);
 }
 {
  const nus_fs_v3_manifest_entry unsorted[]={
   {"z",1u,NUS_FS_V3_MANIFEST_DIRECTORY,0u,0755u,{0}},
   {"a",1u,NUS_FS_V3_MANIFEST_DIRECTORY,0u,0755u,{0}}
  };
  unsigned writes_before=disk.writes;
  uint64_t out_sequence=0u;
  size_t out_files=0u,out_directories=0u,out_failure=SIZE_MAX;
  nus_fs_stream_stage_result out_stage=NUS_FS_STREAM_STAGE_INVALID;
  nus_fs_v3_file_publish_result out_file=NUS_FS_V3_FILE_PUBLISH_INVALID;
  nus_fs_v3_file_publish_result out_directory=NUS_FS_V3_FILE_PUBLISH_INVALID;
  assert(nus_fs_v3_install_manifest_tree(&durable,&mounted,&inodes,&dirs,1u,
   unsorted,2u,open_memory_source,read_memory_source,close_memory_source,&registry,
   10u,1000u,1000u,0u,&tree_workspace,&out_sequence,&out_files,&out_directories,
   &out_failure,&out_stage,&out_file,&out_directory)==NUS_FS_V3_TREE_INSTALL_MANIFEST_INVALID);
  assert(disk.writes==writes_before&&mounted.mounted);
  assert(out_sequence==0u&&out_files==0u&&out_directories==0u&&out_failure==SIZE_MAX);
 }
 nus_fs_stream_stage_result stage_error=NUS_FS_STREAM_STAGE_INVALID;
 nus_fs_v3_file_publish_result publish_error=NUS_FS_V3_FILE_PUBLISH_INVALID;
 nus_fs_v3_file_publish_result directory_error=NUS_FS_V3_FILE_PUBLISH_INVALID;
 uint64_t installed_sequence=0u,map_lba=0u;
 size_t files_installed=0u,directories_installed=0u,failure_index=0u;
 uint8_t block_scratch[BS];
 assert(nus_fs_v3_install_manifest_tree(&durable,&mounted,&inodes,&dirs,1u,
  manifest,2u,open_memory_source,read_memory_source,close_memory_source,&registry,
  10u,1000u,1000u,0u,&tree_workspace,&installed_sequence,&files_installed,
  &directories_installed,&failure_index,&stage_error,&publish_error,&directory_error)
  ==NUS_FS_V3_TREE_INSTALL_OK);
 assert(installed_sequence==2u&&files_installed==1u&&directories_installed==1u);
 assert(failure_index==SIZE_MAX&&stage_error==NUS_FS_STREAM_STAGE_OK);
 assert(publish_error==NUS_FS_V3_FILE_PUBLISH_OK&&directory_error==NUS_FS_V3_FILE_PUBLISH_OK);
 uint64_t boot_inode=directory_bindings[0].inode_number;
 assert(boot_inode==2u&&inodes.count==3u&&dirs.count==2u&&mounted.mounted);
 assert(inodes.slots[0].inode.metadata.link_count==3u);
 const nus_fs_inode_v2_slot *installed=0;
 for(size_t i=0;i<inodes.capacity;i++)
  if(inodes.slots[i].occupied&&inodes.slots[i].inode.metadata.inode_number==3u)installed=&inodes.slots[i];
 assert(installed&&installed->inode.metadata.size_bytes==sizeof file_data);
 map_lba=installed->inode.extent_map_lba;
 assert(installed->inode.extent_map_lba==map_lba&&installed->inode.extent_map_blocks==1u);
 const nus_fs_directory_entry *entry=nus_fs_directory_find(&dirs,boot_inode,"kernel.bin",10u);
 assert(entry&&entry->child_inode==3u);

 /* Re-mount from disk to prove metadata and extent map survive publication. */
 nus_fs_v3_mount remounted={0};
 nus_fs_inode_v2_slot remount_slots[INODE_BYTES/80u],remount_candidates[INODE_BYTES/80u];
 nus_fs_inode_v2_table remount_inodes={remount_slots,INODE_BYTES/80u,0u};
 nus_fs_directory_entry remount_dirs_entries[64],remount_dir_candidates[64];
 nus_fs_directory_table remount_dirs={remount_dirs_entries,64u,0u};
 uint8_t r_journal_payload[JOURNAL_BYTES],r_journal_header[BS],r_bitmap[BITMAP_BYTES];
 uint8_t r_io[BS],r_inode_io[INODE_BYTES],r_dir_io[DIRECTORY_BYTES],r_map_io[BS],r_claim[BITMAP_BYTES];
 nus_fs_data_extent r_extents[4];uint64_t r_sequence=77u;
 assert(nus_fs_directory_table_init(&remount_dirs,remount_dirs_entries,64u)==NUS_FS_DIR_OK);
 assert(nus_fs_mount_v3_durable(&durable,r_journal_payload,sizeof r_journal_payload,
  r_journal_header,sizeof r_journal_header,r_bitmap,sizeof r_bitmap,r_io,sizeof r_io,
  r_inode_io,sizeof r_inode_io,r_dir_io,sizeof r_dir_io,r_map_io,sizeof r_map_io,
  r_extents,4u,r_claim,sizeof r_claim,&remounted,&remount_inodes,remount_candidates,
  INODE_BYTES/80u,&remount_dirs,remount_dir_candidates,64u,&r_sequence)==NUS_FS_V3_MOUNT_OK);
 assert(remounted.mounted&&remount_inodes.count==3u&&remount_dirs.count==2u);
 const nus_fs_directory_entry *persisted=nus_fs_directory_find(&remount_dirs,2u,"kernel.bin",10u);
 assert(persisted&&persisted->child_inode==3u);
 nus_fs_inode_v2 installed_inode={0};installed_inode.metadata=installed->inode.metadata;
 installed_inode.extent_map_lba=installed->inode.extent_map_lba;
 installed_inode.extent_map_blocks=installed->inode.extent_map_blocks;
 size_t read_count=0u;uint64_t map_blocks_read=0u;
 assert(nus_fs_inode_extent_map_load(&dev,&installed_inode,r_map_io,sizeof r_map_io,
  r_extents,4u,&read_count,&map_blocks_read)==NUS_FS_INODE_EXTENT_IO_OK);
 uint8_t recovered_file[sizeof file_data];
 assert(nus_fs_file_read_extents(&dev,r_extents,read_count,sizeof file_data,
  recovered_file,sizeof recovered_file,block_scratch,sizeof block_scratch)==NUS_FS_DATA_OK);
 assert(memcmp(recovered_file,file_data,sizeof file_data)==0);

 /* Duplicate names are rejected before journal commit and leave outputs alone. */
 {
  uint64_t untouched=0xA55Au;
  unsigned writes_before=disk.writes;
  assert(nus_fs_v3_publish_staged_regular_file(&durable,&remounted,&remount_inodes,
   &remount_dirs,1u,2u,"kernel.bin",10u,sizeof file_data,10u,11u,1000u,1000u,0644u,
   map_lba,1u,2u,3u,&w,&untouched)==NUS_FS_V3_FILE_PUBLISH_DUPLICATE);
  assert(untouched==0xA55Au&&disk.writes==writes_before);
 }
 /* A journal commit error makes the live mount unusable; remount sees old metadata. */
 {
  const uint8_t second_data[]={'I','N','I','T'};
  memory_source second_source={second_data,sizeof second_data};
  uint8_t second_digest[32];sha256_bytes(second_data,sizeof second_data,second_digest);
  uint64_t new2=0xBEEFu;
  nus_fs_stream_stage_result stage2=NUS_FS_STREAM_STAGE_INVALID;
  nus_fs_v3_file_publish_result publish2=NUS_FS_V3_FILE_PUBLISH_INVALID;
  disk.fail_write=1;disk.fail_lba=layout.journal_start;
  assert(nus_fs_v3_install_regular_file_stream(&durable,&remounted,&remount_inodes,
   &remount_dirs,1u,2u,"initrd.bin",9u,sizeof second_data,12u,13u,1000u,1000u,0644u,
   read_memory_source,&second_source,second_digest,2u,3u,&stream_workspace,&new2,
   &stage2,&publish2)==NUS_FS_V3_STREAM_INSTALL_RECOVERY_REQUIRED);
  assert(stage2==NUS_FS_STREAM_STAGE_OK&&publish2==NUS_FS_V3_FILE_PUBLISH_RECOVERY_REQUIRED);
  assert(!remounted.mounted&&new2==0xBEEFu);
  disk.fail_write=0;
 }
 {
  nus_fs_v3_mount recovered={0};
  nus_fs_inode_v2_slot recovered_slots[INODE_BYTES/80u],recovered_candidates[INODE_BYTES/80u];
  nus_fs_inode_v2_table recovered_inodes={recovered_slots,INODE_BYTES/80u,0u};
  nus_fs_directory_entry recovered_dirs_entries[64],recovered_dir_candidates[64];
  nus_fs_directory_table recovered_dirs={recovered_dirs_entries,64u,0u};
  uint8_t q_journal_payload[JOURNAL_BYTES],q_journal_header[BS],q_bitmap[BITMAP_BYTES];
  uint8_t q_io[BS],q_inode_io[INODE_BYTES],q_dir_io[DIRECTORY_BYTES],q_map_io[BS],q_claim[BITMAP_BYTES];
  nus_fs_data_extent q_extents[4];uint64_t q_sequence=0u;
  assert(nus_fs_directory_table_init(&recovered_dirs,recovered_dirs_entries,64u)==NUS_FS_DIR_OK);
  assert(nus_fs_mount_v3_durable(&durable,q_journal_payload,sizeof q_journal_payload,
   q_journal_header,sizeof q_journal_header,q_bitmap,sizeof q_bitmap,q_io,sizeof q_io,
   q_inode_io,sizeof q_inode_io,q_dir_io,sizeof q_dir_io,q_map_io,sizeof q_map_io,
   q_extents,4u,q_claim,sizeof q_claim,&recovered,&recovered_inodes,recovered_candidates,
   INODE_BYTES/80u,&recovered_dirs,recovered_dir_candidates,64u,&q_sequence)==NUS_FS_V3_MOUNT_OK);
  assert(recovered.mounted&&recovered_inodes.count==3u&&recovered_dirs.count==2u);
  assert(nus_fs_directory_find(&recovered_dirs,1u,"boot",4u)!=0);
  assert(nus_fs_directory_find(&recovered_dirs,2u,"kernel.bin",10u)!=0);
  assert(nus_fs_directory_find(&recovered_dirs,2u,"initrd.bin",9u)==0);

  /* Non-empty directories are protected; file data and map blocks are reclaimed atomically. */
  const nus_fs_inode_v2_slot *file_slot=0;
  for(size_t i=0u;i<recovered_inodes.capacity;i++)
   if(recovered_inodes.slots[i].occupied&&
      recovered_inodes.slots[i].inode.metadata.inode_number==3u)
    file_slot=&recovered_inodes.slots[i];
  assert(file_slot!=0);
  nus_fs_inode_v2 file_inode=file_slot->inode;
  size_t file_extent_count=0u;uint64_t file_map_blocks=0u;
  assert(nus_fs_inode_extent_map_load(&dev,&file_inode,q_map_io,sizeof q_map_io,
   q_extents,4u,&file_extent_count,&file_map_blocks)==NUS_FS_INODE_EXTENT_IO_OK);
  uint64_t reclaimed_blocks=file_map_blocks;
  for(size_t i=0u;i<file_extent_count;i++)reclaimed_blocks+=q_extents[i].block_count;
  assert(reclaimed_blocks>0u);
  uint64_t delete_sequence=q_sequence+1u;
  assert(nus_fs_v3_unlink_and_reclaim(&durable,&recovered,&recovered_inodes,
   &recovered_dirs,1u,1u,"boot",4u,q_sequence,delete_sequence,&w)
   ==NUS_FS_V3_FILE_PUBLISH_PARENT);
  assert(recovered.mounted&&recovered_inodes.count==3u&&recovered_dirs.count==2u);
  uint64_t allocated_before=recovered.allocator.allocated_count;
  /* Simulate power loss after the redo record is durable but before the first
     home metadata target (the allocation bitmap) can be written. */
  disk.fail_write=1;disk.fail_lba=(int)layout.bitmap_start;
  assert(nus_fs_v3_unlink_and_reclaim(&durable,&recovered,&recovered_inodes,
   &recovered_dirs,1u,2u,"kernel.bin",10u,q_sequence,delete_sequence,&w)
   ==NUS_FS_V3_FILE_PUBLISH_RECOVERY_REQUIRED);
  assert(!recovered.mounted);
  assert(recovered_inodes.count==3u&&recovered_dirs.count==2u);
  assert(recovered.allocator.allocated_count==allocated_before);
  assert(nus_fs_directory_find(&recovered_dirs,2u,"kernel.bin",10u)!=0);
  disk.fail_write=0;

  /* Mount recovery must replay the committed unlink and free the extents. */
  remounted=(nus_fs_v3_mount){0};
  memset(remount_slots,0,sizeof remount_slots);
  memset(remount_candidates,0,sizeof remount_candidates);
  assert(nus_fs_directory_table_init(&remount_dirs,remount_dirs_entries,64u)==NUS_FS_DIR_OK);
  r_sequence=0u;
  assert(nus_fs_mount_v3_durable(&durable,r_journal_payload,sizeof r_journal_payload,
   r_journal_header,sizeof r_journal_header,r_bitmap,sizeof r_bitmap,r_io,sizeof r_io,
   r_inode_io,sizeof r_inode_io,r_dir_io,sizeof r_dir_io,r_map_io,sizeof r_map_io,
   r_extents,4u,r_claim,sizeof r_claim,&remounted,&remount_inodes,remount_candidates,
   INODE_BYTES/80u,&remount_dirs,remount_dir_candidates,64u,&r_sequence)==NUS_FS_V3_MOUNT_OK);
  assert(remounted.mounted&&r_sequence==delete_sequence);
  assert(remount_inodes.count==2u&&remount_dirs.count==2u);
  assert(nus_fs_directory_find(&remount_dirs,2u,"kernel.bin",10u)==0);
  assert(nus_fs_directory_find(&remount_dirs,1u,"boot",4u)!=0);
  assert(remounted.allocator.allocated_count+reclaimed_blocks==allocated_before);
  for(uint64_t b=0u;b<file_map_blocks;b++)
   assert(!nus_fs_block_is_allocated(&remounted.allocator,file_inode.extent_map_lba+b));
  for(size_t i=0u;i<file_extent_count;i++)
   for(uint64_t b=0u;b<q_extents[i].block_count;b++)
    assert(!nus_fs_block_is_allocated(&remounted.allocator,q_extents[i].physical_lba+b));

  /* With the file gone, the now-empty directory can be removed normally. */
  assert(nus_fs_v3_unlink_and_reclaim(&durable,&remounted,&remount_inodes,
   &remount_dirs,1u,1u,"boot",4u,r_sequence,r_sequence+1u,&w)
   ==NUS_FS_V3_FILE_PUBLISH_OK);
  assert(remounted.mounted&&remount_inodes.count==1u&&remount_dirs.count==0u);
  assert(remount_inodes.slots[0].inode.metadata.link_count==2u);

  /* A final independent mount sees the empty root and the reclaimed blocks. */
  remounted=(nus_fs_v3_mount){0};
  memset(remount_slots,0,sizeof remount_slots);
  memset(remount_candidates,0,sizeof remount_candidates);
  assert(nus_fs_directory_table_init(&remount_dirs,remount_dirs_entries,64u)==NUS_FS_DIR_OK);
  r_sequence=0u;
  assert(nus_fs_mount_v3_durable(&durable,r_journal_payload,sizeof r_journal_payload,
   r_journal_header,sizeof r_journal_header,r_bitmap,sizeof r_bitmap,r_io,sizeof r_io,
   r_inode_io,sizeof r_inode_io,r_dir_io,sizeof r_dir_io,r_map_io,sizeof r_map_io,
   r_extents,4u,r_claim,sizeof r_claim,&remounted,&remount_inodes,remount_candidates,
   INODE_BYTES/80u,&remount_dirs,remount_dir_candidates,64u,&r_sequence)==NUS_FS_V3_MOUNT_OK);
  assert(remounted.mounted&&remount_inodes.count==1u&&remount_dirs.count==0u);
  assert(remount_inodes.slots[0].inode.metadata.link_count==2u);
  for(uint64_t b=0u;b<file_map_blocks;b++)
   assert(!nus_fs_block_is_allocated(&remounted.allocator,file_inode.extent_map_lba+b));
  for(size_t i=0u;i<file_extent_count;i++)
   for(uint64_t b=0u;b<q_extents[i].block_count;b++)
    assert(!nus_fs_block_is_allocated(&remounted.allocator,q_extents[i].physical_lba+b));
 }
 return 0;
}
