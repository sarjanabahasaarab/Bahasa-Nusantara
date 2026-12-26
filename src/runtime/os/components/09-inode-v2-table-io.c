#include "09-inode-v2-table-io.h"
#include <string.h>

nus_fs_inode_v2_io_result nus_fs_inode_v2_table_load(
    const nus_block_device *device, uint64_t table_lba, uint64_t table_blocks,
    uint64_t root_inode, nus_fs_inode_v2_table *table,
    uint8_t *scratch, size_t scratch_capacity) {
    uint64_t bytes64, records64, i;
    size_t count, used = 0u;
    int root_seen = 0;
    if (device == 0 || table == 0 || table->slots == 0 ||
        table->capacity == 0u || scratch == 0 || root_inode == 0u ||
        table_blocks == 0u || device->block_size == 0u)
        return NUS_FS_INODE_V2_IO_INVALID;
    if (table_lba >= device->total_blocks ||
        table_blocks > device->total_blocks - table_lba)
        return NUS_FS_INODE_V2_IO_RANGE;
    if (table_blocks > UINT64_MAX / device->block_size)
        return NUS_FS_INODE_V2_IO_RANGE;
    bytes64 = table_blocks * device->block_size;
    records64 = bytes64 / NUS_FS_INODE_V2_RECORD_BYTES;
    if (bytes64 > SIZE_MAX || bytes64 > scratch_capacity)
        return NUS_FS_INODE_V2_IO_BUFFER_SMALL;
    if (records64 > SIZE_MAX || records64 > table->capacity)
        return NUS_FS_INODE_V2_IO_TABLE_FULL;
    if (nus_block_device_read(device, table_lba, table_blocks,
                              scratch, scratch_capacity) != NUS_BLOCK_IO_OK)
        return NUS_FS_INODE_V2_IO_DEVICE;
    count = (size_t)records64;
    for (i = 0u; i < records64; ++i) {
        nus_fs_inode_v2 current;
        if (nus_fs_inode_v2_decode(scratch+(size_t)i*NUS_FS_INODE_V2_RECORD_BYTES,
                NUS_FS_INODE_V2_RECORD_BYTES,&current)!=NUS_FS_INODE_V2_OK)
            return NUS_FS_INODE_V2_IO_CORRUPT;
        if (current.metadata.inode_number==0u) continue;
        for (size_t j=0u;j<(size_t)i;++j) {
            nus_fs_inode_v2 prior;
            if (nus_fs_inode_v2_decode(scratch+j*NUS_FS_INODE_V2_RECORD_BYTES,
                    NUS_FS_INODE_V2_RECORD_BYTES,&prior)!=NUS_FS_INODE_V2_OK)
                return NUS_FS_INODE_V2_IO_CORRUPT;
            if (prior.metadata.inode_number!=0u &&
                prior.metadata.inode_number==current.metadata.inode_number)
                return NUS_FS_INODE_V2_IO_DUPLICATE;
        }
        if (current.metadata.inode_number==root_inode &&
            current.metadata.type==NUS_FS_NODE_DIRECTORY) root_seen=1;
        ++used;
    }
    if (!root_seen) return NUS_FS_INODE_V2_IO_ROOT_MISSING;
    if (used>table->capacity) return NUS_FS_INODE_V2_IO_TABLE_FULL;
    for (i=0u;i<table->capacity;++i) {
        table->slots[i].inode=(nus_fs_inode_v2){0};
        table->slots[i].occupied=0;
    }
    used=0u;
    for (i=0u;i<(uint64_t)count;++i) {
        nus_fs_inode_v2 current;
        if (nus_fs_inode_v2_decode(scratch+(size_t)i*NUS_FS_INODE_V2_RECORD_BYTES,
                NUS_FS_INODE_V2_RECORD_BYTES,&current)!=NUS_FS_INODE_V2_OK)
            return NUS_FS_INODE_V2_IO_CORRUPT;
        if (current.metadata.inode_number==0u) continue;
        table->slots[used].inode=current;
        table->slots[used].occupied=1;
        ++used;
    }
    table->count=used;
    return NUS_FS_INODE_V2_IO_OK;
}

nus_fs_inode_v2_io_result nus_fs_inode_v2_table_store(
    const nus_block_device *device,uint64_t table_lba,uint64_t table_blocks,
    uint64_t root_inode,const nus_fs_inode_v2_table *table,
    uint8_t *scratch,size_t scratch_capacity,uint64_t *blocks_written) {
    uint64_t bytes64,records64,i;
    size_t occupied=0u;
    int root_seen=0;
    if (device==0 || table==0 || table->slots==0 || table->capacity==0u ||
        scratch==0 || blocks_written==0 || root_inode==0u || table_blocks==0u ||
        device->block_size==0u || device->write_blocks==0)
        return NUS_FS_INODE_V2_IO_INVALID;
    if (table_lba>=device->total_blocks ||
        table_blocks>device->total_blocks-table_lba ||
        table_blocks>UINT64_MAX/device->block_size)
        return NUS_FS_INODE_V2_IO_RANGE;
    bytes64=table_blocks*device->block_size;
    records64=bytes64/NUS_FS_INODE_V2_RECORD_BYTES;
    if (bytes64>SIZE_MAX || bytes64>scratch_capacity)
        return NUS_FS_INODE_V2_IO_BUFFER_SMALL;
    if (records64>SIZE_MAX || records64>table->capacity)
        return NUS_FS_INODE_V2_IO_TABLE_FULL;

    /* Validate all slots before any write; reject records that cannot fit. */
    for (i=0u;i<(uint64_t)table->capacity;++i) {
        const nus_fs_inode_v2 *current;
        if (!table->slots[i].occupied) continue;
        if (i>=records64) return NUS_FS_INODE_V2_IO_TABLE_FULL;
        current=&table->slots[i].inode;
        if (nus_fs_inode_v2_encode(current,scratch,
                NUS_FS_INODE_V2_RECORD_BYTES)!=NUS_FS_INODE_V2_OK)
            return NUS_FS_INODE_V2_IO_CORRUPT;
        for (size_t j=0u;j<(size_t)i;++j)
            if (table->slots[j].occupied &&
                table->slots[j].inode.metadata.inode_number==
                    current->metadata.inode_number)
                return NUS_FS_INODE_V2_IO_DUPLICATE;
        if (current->metadata.inode_number==root_inode &&
            current->metadata.type==NUS_FS_NODE_DIRECTORY) root_seen=1;
        ++occupied;
    }
    if (occupied!=table->count) return NUS_FS_INODE_V2_IO_CORRUPT;
    if (!root_seen) return NUS_FS_INODE_V2_IO_ROOT_MISSING;

    memset(scratch,0,(size_t)bytes64);
    for (i=0u;i<records64;++i) {
        if (!table->slots[i].occupied) continue;
        if (nus_fs_inode_v2_encode(&table->slots[i].inode,
                scratch+(size_t)i*NUS_FS_INODE_V2_RECORD_BYTES,
                NUS_FS_INODE_V2_RECORD_BYTES)!=NUS_FS_INODE_V2_OK)
            return NUS_FS_INODE_V2_IO_CORRUPT;
    }
    if (nus_block_device_write(device,table_lba,table_blocks,scratch,
            (size_t)bytes64)!=NUS_BLOCK_IO_OK)
        return NUS_FS_INODE_V2_IO_DEVICE;
    *blocks_written=table_blocks;
    return NUS_FS_INODE_V2_IO_OK;
}


nus_fs_inode_v2_io_result nus_fs_inode_v2_table_encode(
 const nus_fs_inode_v2_table *table,uint64_t table_blocks,uint32_t block_size,
 uint64_t root_inode,uint8_t *image,size_t image_capacity) {
 uint64_t bytes64,records64; size_t occupied=0u; int root_seen=0;
 if(!table||!table->slots||!table->capacity||!root_inode||!image||
    !table_blocks||!block_size) return NUS_FS_INODE_V2_IO_INVALID;
 if(table_blocks>UINT64_MAX/block_size) return NUS_FS_INODE_V2_IO_RANGE;
 bytes64=table_blocks*(uint64_t)block_size;
 records64=bytes64/NUS_FS_INODE_V2_RECORD_BYTES;
 if(bytes64>SIZE_MAX||bytes64>image_capacity) return NUS_FS_INODE_V2_IO_BUFFER_SMALL;
 if(records64>SIZE_MAX||records64>table->capacity) return NUS_FS_INODE_V2_IO_TABLE_FULL;
 if(table->capacity>SIZE_MAX/sizeof(*table->slots)) return NUS_FS_INODE_V2_IO_INVALID;
 if((uintptr_t)image>UINTPTR_MAX-(size_t)bytes64 ||
    ((uintptr_t)image<(uintptr_t)table+sizeof(*table) &&
     (uintptr_t)table<(uintptr_t)image+(size_t)bytes64))
  return NUS_FS_INODE_V2_IO_INVALID;
 if((uintptr_t)image>UINTPTR_MAX-(size_t)bytes64 ||
    (uintptr_t)table->slots>UINTPTR_MAX-table->capacity*sizeof(*table->slots) ||
    ((uintptr_t)image<(uintptr_t)table->slots+table->capacity*sizeof(*table->slots) &&
     (uintptr_t)table->slots<(uintptr_t)image+(size_t)bytes64))
  return NUS_FS_INODE_V2_IO_INVALID;
 for(size_t i=0u;i<table->capacity;++i) {
  const nus_fs_inode_v2_slot *slot=&table->slots[i];
  if(slot->occupied!=0&&slot->occupied!=1) return NUS_FS_INODE_V2_IO_CORRUPT;
  if(!slot->occupied) continue;
  if(i>=records64) return NUS_FS_INODE_V2_IO_TABLE_FULL;
  if(nus_fs_inode_v2_encode(&slot->inode,image,NUS_FS_INODE_V2_RECORD_BYTES)!=NUS_FS_INODE_V2_OK)
   return NUS_FS_INODE_V2_IO_CORRUPT;
  for(size_t j=0u;j<i;++j)
   if(table->slots[j].occupied&&table->slots[j].inode.metadata.inode_number==
      slot->inode.metadata.inode_number) return NUS_FS_INODE_V2_IO_DUPLICATE;
  if(slot->inode.metadata.inode_number==root_inode&&
     slot->inode.metadata.type==NUS_FS_NODE_DIRECTORY) root_seen=1;
  ++occupied;
 }
 if(occupied!=table->count) return NUS_FS_INODE_V2_IO_CORRUPT;
 if(!root_seen) return NUS_FS_INODE_V2_IO_ROOT_MISSING;
 memset(image,0,(size_t)bytes64);
 for(size_t i=0u;i<table->capacity&&i<(size_t)records64;++i) {
  if(!table->slots[i].occupied) continue;
  if(nus_fs_inode_v2_encode(&table->slots[i].inode,
      image+i*NUS_FS_INODE_V2_RECORD_BYTES,
      NUS_FS_INODE_V2_RECORD_BYTES)!=NUS_FS_INODE_V2_OK)
   return NUS_FS_INODE_V2_IO_CORRUPT;
 }
 return NUS_FS_INODE_V2_IO_OK;
}
