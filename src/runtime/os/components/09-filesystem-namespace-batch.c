#include "09-filesystem-namespace-batch.h"
#include <string.h>

static nus_fs_inode_v2_slot *find_v2(nus_fs_inode_v2_table *table,uint64_t id) {
    for(size_t i=0u;i<table->capacity;++i)
        if(table->slots[i].occupied && table->slots[i].inode.metadata.inode_number==id)
            return &table->slots[i];
    return 0;
}
static nus_fs_namespace_batch_result encode_dirs(
    const nus_block_device *device,const nus_fs_directory_table *table,
    uint8_t *image,size_t bytes) {
    size_t used=0u;
    if(!device||!table||!table->entries||!table->capacity||
       table->count>table->capacity||!image||!device->block_size||
       bytes%device->block_size||bytes%NUS_FS_DIRECTORY_RECORD_BYTES)
        return NUS_FS_NAMESPACE_BATCH_INVALID;
    if(bytes/NUS_FS_DIRECTORY_RECORD_BYTES<table->count)
        return NUS_FS_NAMESPACE_BATCH_STORAGE;
    memset(image,0,bytes);
    for(size_t i=0u;i<table->capacity;++i) {
        const nus_fs_directory_entry *e=&table->entries[i];
        if(e->occupied!=0&&e->occupied!=1)return NUS_FS_NAMESPACE_BATCH_INVALID;
        if(!e->occupied)continue;
        if(!e->parent_inode||!e->child_inode||!e->name_length||
           e->name_length>NUS_FS_NAME_MAX||e->name[e->name_length]!='\0')
            return NUS_FS_NAMESPACE_BATCH_INVALID;
        if(nus_fs_directory_record_encode(e->parent_inode,e->child_inode,
           e->name,e->name_length,image+used*NUS_FS_DIRECTORY_RECORD_BYTES,
           bytes-used*NUS_FS_DIRECTORY_RECORD_BYTES)!=NUS_FS_DIR_RECORD_OK)
            return NUS_FS_NAMESPACE_BATCH_INVALID;
        ++used;
    }
    return used==table->count?NUS_FS_NAMESPACE_BATCH_OK:NUS_FS_NAMESPACE_BATCH_INVALID;
}
static nus_fs_namespace_batch_result commit_candidates(
    const nus_fs_journal_durable_device *durable,
    uint64_t root_inode,uint64_t inode_lba,uint64_t inode_blocks,
    uint64_t dir_lba,uint64_t dir_blocks,
    nus_fs_inode_v2_table *live_inodes,nus_fs_directory_table *live_dirs,
    nus_fs_inode_v2_table *candidate_inodes,nus_fs_directory_table *candidate_dirs,
    uint8_t *payload,size_t payload_capacity,uint8_t *scratch,size_t scratch_capacity,
    uint64_t journal_lba,uint64_t journal_blocks,uint64_t sequence) {
    const nus_block_device *device;
    uint64_t inode_bytes64,dir_bytes64;
    size_t inode_bytes,dir_bytes;
    nus_fs_journal_target targets[2];
    nus_fs_journal_result jr;
    nus_fs_namespace_batch_result er;
    if(!durable||!durable->device||!durable->flush||!payload||!scratch||!sequence)
        return NUS_FS_NAMESPACE_BATCH_INVALID;
    device=durable->device;
    if(!device->block_size||inode_lba>=device->total_blocks||
       inode_blocks>device->total_blocks-inode_lba||
       dir_lba>=device->total_blocks||dir_blocks>device->total_blocks-dir_lba||
       (inode_lba<dir_lba+dir_blocks&&dir_lba<inode_lba+inode_blocks)||
       inode_blocks>UINT64_MAX/device->block_size||
       dir_blocks>UINT64_MAX/device->block_size)
        return NUS_FS_NAMESPACE_BATCH_INVALID;
    inode_bytes64=inode_blocks*(uint64_t)device->block_size;
    dir_bytes64=dir_blocks*(uint64_t)device->block_size;
    if(inode_bytes64>SIZE_MAX||dir_bytes64>SIZE_MAX||
       inode_bytes64>SIZE_MAX-dir_bytes64||
       payload_capacity<(size_t)(inode_bytes64+dir_bytes64))
        return NUS_FS_NAMESPACE_BATCH_STORAGE;
    inode_bytes=(size_t)inode_bytes64;dir_bytes=(size_t)dir_bytes64;
    if(nus_fs_inode_v2_table_encode(candidate_inodes,inode_blocks,
       device->block_size,root_inode,payload,inode_bytes)!=NUS_FS_INODE_V2_IO_OK)
        return NUS_FS_NAMESPACE_BATCH_INVALID;
    er=encode_dirs(device,candidate_dirs,payload+inode_bytes,dir_bytes);
    if(er!=NUS_FS_NAMESPACE_BATCH_OK)return er;
    targets[0].target_lba=inode_lba;targets[0].block_count=inode_blocks;
    targets[0].payload_offset_blocks=0u;
    targets[1].target_lba=dir_lba;targets[1].block_count=dir_blocks;
    targets[1].payload_offset_blocks=inode_blocks;
    jr=nus_fs_journal_batch_commit_durable(durable,journal_lba,journal_blocks,
        targets,2u,payload,inode_bytes+dir_bytes,sequence,scratch,scratch_capacity);
    if(jr!=NUS_FS_JOURNAL_OK)return NUS_FS_NAMESPACE_BATCH_STORAGE;
    memcpy(live_inodes->slots,candidate_inodes->slots,
           live_inodes->capacity*sizeof(*live_inodes->slots));
    live_inodes->count=candidate_inodes->count;
    memcpy(live_dirs->entries,candidate_dirs->entries,
           live_dirs->capacity*sizeof(*live_dirs->entries));
    live_dirs->count=candidate_dirs->count;
    return NUS_FS_NAMESPACE_BATCH_OK;
}
static int validate_inputs(const nus_fs_journal_durable_device *durable,
    nus_fs_inode_v2_table *inodes,nus_fs_directory_table *dirs,
    nus_fs_inode_v2_slot *inode_slots,size_t inode_capacity,
    nus_fs_directory_entry *dir_entries,size_t dir_capacity,
    const uint8_t *payload,const uint8_t *scratch,uint64_t sequence) {
    return durable&&durable->device&&durable->flush&&inodes&&inodes->slots&&
      inodes->capacity&&inodes->count<=inodes->capacity&&dirs&&dirs->entries&&
      dirs->capacity&&dirs->count<=dirs->capacity&&inode_slots&&
      inode_capacity>=inodes->capacity&&dir_entries&&dir_capacity>=dirs->capacity&&
      payload&&scratch&&sequence;
}
static void clone_tables(nus_fs_inode_v2_table *ci,nus_fs_directory_table *cd,
    nus_fs_inode_v2_table *in,nus_fs_directory_table *dirs,
    nus_fs_inode_v2_slot *is,nus_fs_directory_entry *de) {
    memcpy(is,in->slots,in->capacity*sizeof(*is));
    *ci=*in;ci->slots=is;
    memcpy(de,dirs->entries,dirs->capacity*sizeof(*de));
    *cd=*dirs;cd->entries=de;
}
nus_fs_namespace_batch_result nus_fs_namespace_create_journaled_durable(
    const nus_fs_journal_durable_device *durable,uint64_t root_inode,
    uint64_t inode_lba,uint64_t inode_blocks,uint64_t directory_lba,
    uint64_t directory_blocks,nus_fs_inode_v2_table *inodes,
    nus_fs_directory_table *directories,nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,const nus_fs_inode_v2 *new_inode,
    uint64_t parent_inode,const char *name,size_t name_length,uint8_t *payload,
    size_t payload_capacity,uint8_t *journal_scratch,size_t journal_scratch_capacity,
    uint64_t journal_lba,uint64_t journal_blocks,uint64_t sequence) {
    nus_fs_inode_v2_table ci; nus_fs_directory_table cd;
    nus_fs_inode_v2_slot *free_slot=0; nus_fs_inode_v2_slot *parent;
    if(!validate_inputs(durable,inodes,directories,candidate_inode_slots,
       candidate_inode_capacity,candidate_directory_entries,candidate_directory_capacity,
       payload,journal_scratch,sequence)||!root_inode||!new_inode||!parent_inode||
       !name||!name_length||name_length>NUS_FS_NAME_MAX||
       !nus_fs_metadata_validate(&new_inode->metadata))
        return NUS_FS_NAMESPACE_BATCH_INVALID;
    parent=find_v2(inodes,parent_inode);
    if(!parent)return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    if(parent->inode.metadata.type!=NUS_FS_NODE_DIRECTORY)
        return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    if(find_v2(inodes,new_inode->metadata.inode_number)||
       nus_fs_directory_find(directories,parent_inode,name,name_length))
        return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    if(inodes->count>=inodes->capacity||directories->count>=directories->capacity)
        return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    clone_tables(&ci,&cd,inodes,directories,candidate_inode_slots,candidate_directory_entries);
    for(size_t i=0u;i<ci.capacity;++i)if(!ci.slots[i].occupied){free_slot=&ci.slots[i];break;}
    if(!free_slot)return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    free_slot->inode=*new_inode;free_slot->occupied=1;++ci.count;
    if(nus_fs_directory_insert(&cd,parent_inode,new_inode->metadata.inode_number,
       name,name_length)!=NUS_FS_DIR_OK)return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    return commit_candidates(durable,root_inode,inode_lba,inode_blocks,directory_lba,
       directory_blocks,inodes,directories,&ci,&cd,payload,payload_capacity,
       journal_scratch,journal_scratch_capacity,journal_lba,journal_blocks,sequence);
}
nus_fs_namespace_batch_result nus_fs_namespace_unlink_journaled_durable(
    const nus_fs_journal_durable_device *durable,uint64_t root_inode,
    uint64_t inode_lba,uint64_t inode_blocks,uint64_t directory_lba,
    uint64_t directory_blocks,nus_fs_inode_v2_table *inodes,
    nus_fs_directory_table *directories,nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,uint64_t parent_inode,const char *name,
    size_t name_length,uint8_t *payload,size_t payload_capacity,
    uint8_t *journal_scratch,size_t journal_scratch_capacity,uint64_t journal_lba,
    uint64_t journal_blocks,uint64_t sequence) {
    nus_fs_inode_v2_table ci; nus_fs_directory_table cd;
    const nus_fs_directory_entry *entry; nus_fs_inode_v2_slot *target;
    uint64_t target_id;
    if(!validate_inputs(durable,inodes,directories,candidate_inode_slots,
       candidate_inode_capacity,candidate_directory_entries,candidate_directory_capacity,
       payload,journal_scratch,sequence)||!root_inode||!parent_inode||!name||
       !name_length||name_length>NUS_FS_NAME_MAX)
        return NUS_FS_NAMESPACE_BATCH_INVALID;
    if(!find_v2(inodes,parent_inode))return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    {
        nus_fs_inode_v2_slot *p=find_v2(inodes,parent_inode);
        if(p->inode.metadata.type!=NUS_FS_NODE_DIRECTORY)
            return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    }
    entry=nus_fs_directory_find(directories,parent_inode,name,name_length);
    if(!entry)return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    target_id=entry->child_inode;
    if(target_id==root_inode)return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    target=find_v2(inodes,target_id);
    if(!target)return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    if((target->inode.metadata.flags&NUS_FS_META_IMMUTABLE)!=0u)
        return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    if(target->inode.metadata.type==NUS_FS_NODE_DIRECTORY) {
        for(size_t i=0u;i<directories->capacity;++i)
            if(directories->entries[i].occupied&&
               directories->entries[i].parent_inode==target_id)
                return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    }
    clone_tables(&ci,&cd,inodes,directories,candidate_inode_slots,candidate_directory_entries);
    if(nus_fs_directory_remove(&cd,parent_inode,name,name_length)!=NUS_FS_DIR_OK)
        return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    target=find_v2(&ci,target_id);
    if(!target)return NUS_FS_NAMESPACE_BATCH_NAMESPACE;
    target->occupied=0;memset(&target->inode,0,sizeof(target->inode));
    --ci.count;
    return commit_candidates(durable,root_inode,inode_lba,inode_blocks,directory_lba,
       directory_blocks,inodes,directories,&ci,&cd,payload,payload_capacity,
       journal_scratch,journal_scratch_capacity,journal_lba,journal_blocks,sequence);
}
