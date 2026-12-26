#include "09-directory-record-v2.h"
#include <string.h>

static uint16_t read16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static uint64_t read64(const uint8_t *p) {
    uint64_t value = 0u;
    for (unsigned i = 0u; i < 8u; ++i)
        value |= (uint64_t)p[i] << (i * 8u);
    return value;
}
static int bytes_zero(const uint8_t *p, size_t n) {
    for (size_t i = 0u; i < n; ++i)
        if (p[i] != 0u) return 0;
    return 1;
}
static int valid_name_bytes(const uint8_t *name, size_t length) {
    if (length == 0u || length > NUS_FS_NAME_MAX) return 0;
    if ((length == 1u && name[0] == '.') ||
        (length == 2u && name[0] == '.' && name[1] == '.')) return 0;
    for (size_t i = 0u; i < length; ++i) {
        uint8_t c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}
static const nus_fs_inode_v2_slot *find_inode(
    const nus_fs_inode_v2_table *table, uint64_t inode_number) {
    for (size_t i = 0u; i < table->capacity; ++i) {
        const nus_fs_inode_v2_slot *slot = &table->slots[i];
        if (slot->occupied && slot->inode.metadata.inode_number == inode_number)
            return slot;
    }
    return 0;
}
static int inode_table_valid(const nus_fs_inode_v2_table *table) {
    uint8_t encoded[NUS_FS_INODE_V2_RECORD_BYTES];
    size_t occupied = 0u;
    if (table == 0 || table->slots == 0 || table->capacity == 0u ||
        table->count > table->capacity) return 0;
    for (size_t i = 0u; i < table->capacity; ++i) {
        const nus_fs_inode_v2_slot *slot = &table->slots[i];
        if (slot->occupied != 0 && slot->occupied != 1) return 0;
        if (!slot->occupied) continue;
        if (nus_fs_inode_v2_encode(&slot->inode, encoded, sizeof encoded) !=
            NUS_FS_INODE_V2_OK) return 0;
        for (size_t j = 0u; j < i; ++j) {
            const nus_fs_inode_v2_slot *prior = &table->slots[j];
            if (prior->occupied &&
                prior->inode.metadata.inode_number ==
                    slot->inode.metadata.inode_number) return 0;
        }
        ++occupied;
    }
    return occupied == table->count;
}


static int ranges_overlap(const void *a,size_t an,const void *b,size_t bn) {
 uintptr_t aa=(uintptr_t)a,bb=(uintptr_t)b;
 if(an>UINTPTR_MAX-aa||bn>UINTPTR_MAX-bb)return 1;
 return aa<bb+bn&&bb<aa+an;
}
static void write16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void write64(uint8_t *p,uint64_t v){for(unsigned i=0u;i<8u;++i)p[i]=(uint8_t)(v>>(i*8u));}
nus_fs_directory_record_result nus_fs_directory_record_v2_encode(
 const nus_fs_inode_v2_table *inodes,const nus_fs_directory_table *directories,
 uint8_t *bytes,size_t length) {
 size_t occupied=0u;
 if(!bytes||!directories||!directories->entries||!directories->capacity||
    directories->count>directories->capacity||!inode_table_valid(inodes)||
    length%NUS_FS_DIRECTORY_RECORD_BYTES!=0u) return NUS_FS_DIR_RECORD_INVALID;
 if(directories->capacity>SIZE_MAX/sizeof(*directories->entries))
  return NUS_FS_DIR_RECORD_INVALID;
 if(inodes->capacity>SIZE_MAX/sizeof(*inodes->slots)||
    ranges_overlap(bytes,length,directories,sizeof(*directories))||
    ranges_overlap(bytes,length,inodes,sizeof(*inodes))||
    ranges_overlap(bytes,length,directories->entries,
       directories->capacity*sizeof(*directories->entries))||
    ranges_overlap(bytes,length,inodes->slots,
       inodes->capacity*sizeof(*inodes->slots)))
  return NUS_FS_DIR_RECORD_INVALID;
 if(length/NUS_FS_DIRECTORY_RECORD_BYTES<directories->count)
  return NUS_FS_DIR_RECORD_TABLE_FULL;
 memset(bytes,0,length);
 for(size_t i=0u;i<directories->capacity;++i) {
  const nus_fs_directory_entry *entry=&directories->entries[i];
  if(entry->occupied!=0&&entry->occupied!=1) return NUS_FS_DIR_RECORD_CORRUPT;
  if(!entry->occupied) continue;
  const nus_fs_inode_v2_slot *parent=find_inode(inodes,entry->parent_inode);
  const nus_fs_inode_v2_slot *child=find_inode(inodes,entry->child_inode);
  if(!parent||!child) return NUS_FS_DIR_RECORD_INODE_MISSING;
  if(parent->inode.metadata.type!=NUS_FS_NODE_DIRECTORY)
   return NUS_FS_DIR_RECORD_PARENT_NOT_DIRECTORY;
  if(entry->name_length==0u||entry->name_length>NUS_FS_NAME_MAX||
     !valid_name_bytes((const uint8_t*)entry->name,entry->name_length)||
     entry->name[entry->name_length]!='\0')
   return NUS_FS_DIR_RECORD_INVALID;
  for(size_t j=0u;j<i;++j) {
   const nus_fs_directory_entry *prior=&directories->entries[j];
   if(prior->occupied&&prior->parent_inode==entry->parent_inode&&
      prior->name_length==entry->name_length&&
      memcmp(prior->name,entry->name,entry->name_length)==0)
    return NUS_FS_DIR_RECORD_DUPLICATE;
  }
  uint8_t *record=bytes+occupied*NUS_FS_DIRECTORY_RECORD_BYTES;
  write64(record,entry->parent_inode);write64(record+8u,entry->child_inode);
  write16(record+16u,(uint16_t)entry->name_length);
  memcpy(record+24u,entry->name,entry->name_length);
  ++occupied;
 }
 return occupied==directories->count?NUS_FS_DIR_RECORD_OK:NUS_FS_DIR_RECORD_CORRUPT;
}

nus_fs_directory_record_result nus_fs_directory_record_v2_load(
    const uint8_t *bytes, size_t length,
    const nus_fs_inode_v2_table *inodes,
    nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_entries,
    size_t candidate_capacity) {
    nus_fs_directory_table candidate;
    if (bytes == 0 || directories == 0 || directories->entries == 0 ||
        directories->capacity == 0u ||
        directories->count > directories->capacity ||
        candidate_entries == 0 || candidate_entries == directories->entries ||
        candidate_capacity < directories->capacity ||
        length % NUS_FS_DIRECTORY_RECORD_BYTES != 0u ||
        !inode_table_valid(inodes))
        return NUS_FS_DIR_RECORD_INVALID;

    candidate.entries = candidate_entries;
    candidate.capacity = directories->capacity;
    candidate.count = 0u;
    if (nus_fs_directory_table_init(&candidate, candidate_entries,
                                    directories->capacity) != NUS_FS_DIR_OK)
        return NUS_FS_DIR_RECORD_INVALID;

    for (size_t offset = 0u; offset < length;
         offset += NUS_FS_DIRECTORY_RECORD_BYTES) {
        const uint8_t *record = bytes + offset;
        uint64_t parent, child;
        size_t name_length;
        const nus_fs_inode_v2_slot *parent_slot;
        const nus_fs_inode_v2_slot *child_slot;
        nus_fs_directory_result inserted;

        if (bytes_zero(record, NUS_FS_DIRECTORY_RECORD_BYTES)) continue;
        parent = read64(record);
        child = read64(record + 8u);
        name_length = read16(record + 16u);
        if (parent == 0u || child == 0u || name_length == 0u ||
            name_length > NUS_FS_NAME_MAX || read16(record + 18u) != 0u ||
            !bytes_zero(record + 20u, 4u) ||
            !valid_name_bytes(record + 24u, name_length) ||
            !bytes_zero(record + 24u + name_length, 64u - name_length))
            return NUS_FS_DIR_RECORD_CORRUPT;

        parent_slot = find_inode(inodes, parent);
        child_slot = find_inode(inodes, child);
        if (parent_slot == 0 || child_slot == 0)
            return NUS_FS_DIR_RECORD_INODE_MISSING;
        if (parent_slot->inode.metadata.type != NUS_FS_NODE_DIRECTORY)
            return NUS_FS_DIR_RECORD_PARENT_NOT_DIRECTORY;

        inserted = nus_fs_directory_insert(&candidate, parent, child,
            (const char *)(record + 24u), name_length);
        if (inserted == NUS_FS_DIR_DUPLICATE)
            return NUS_FS_DIR_RECORD_DUPLICATE;
        if (inserted == NUS_FS_DIR_FULL)
            return NUS_FS_DIR_RECORD_TABLE_FULL;
        if (inserted != NUS_FS_DIR_OK)
            return NUS_FS_DIR_RECORD_CORRUPT;
    }

    memcpy(directories->entries, candidate.entries,
           directories->capacity * sizeof(*directories->entries));
    directories->count = candidate.count;
    return NUS_FS_DIR_RECORD_OK;
}
