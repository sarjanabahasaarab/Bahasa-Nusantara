#include "09-inode-table-io.h"
#include <string.h>

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t read_le64(const uint8_t *p) {
    return (uint64_t)read_le32(p) | ((uint64_t)read_le32(p + 4) << 32);
}
static void write_le32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
    p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void write_le64(uint8_t *p, uint64_t v) {
    write_le32(p,(uint32_t)v); write_le32(p+4,(uint32_t)(v>>32));
}
static int all_zero(const uint8_t *p, size_t n) {
    size_t i;
    for (i=0u;i<n;++i) if (p[i] != 0u) return 0;
    return 1;
}

nus_fs_inode_io_result nus_fs_inode_record_encode(
    const nus_fs_metadata *m, uint8_t *bytes, size_t length) {
    if (m == 0 || bytes == 0 || length < NUS_FS_INODE_DISK_RECORD_BYTES)
        return NUS_FS_INODE_IO_INVALID;
    if (!nus_fs_metadata_validate(m)) return NUS_FS_INODE_IO_CORRUPT;
    memset(bytes,0,NUS_FS_INODE_DISK_RECORD_BYTES);
    write_le64(bytes,m->inode_number);
    write_le64(bytes+8,m->size_bytes);
    write_le64(bytes+16,m->created_ns);
    write_le64(bytes+24,m->modified_ns);
    write_le32(bytes+32,m->owner_id);
    write_le32(bytes+36,m->group_id);
    write_le32(bytes+40,m->permissions);
    write_le32(bytes+44,m->link_count);
    write_le32(bytes+48,m->flags);
    write_le32(bytes+52,(uint32_t)m->type);
    return NUS_FS_INODE_IO_OK;
}

nus_fs_inode_io_result nus_fs_inode_record_decode(
    const uint8_t *bytes, size_t length, nus_fs_metadata *metadata,
    int *is_unused) {
    nus_fs_metadata decoded;
    if (bytes == 0 || metadata == 0 || is_unused == 0 ||
        length < NUS_FS_INODE_DISK_RECORD_BYTES)
        return NUS_FS_INODE_IO_INVALID;
    if (all_zero(bytes,NUS_FS_INODE_DISK_RECORD_BYTES)) {
        *is_unused=1;
        *metadata=(nus_fs_metadata){0};
        return NUS_FS_INODE_IO_OK;
    }
    if (!all_zero(bytes+56,8u)) return NUS_FS_INODE_IO_CORRUPT;
    decoded.inode_number=read_le64(bytes);
    decoded.size_bytes=read_le64(bytes+8);
    decoded.created_ns=read_le64(bytes+16);
    decoded.modified_ns=read_le64(bytes+24);
    decoded.owner_id=read_le32(bytes+32);
    decoded.group_id=read_le32(bytes+36);
    decoded.permissions=read_le32(bytes+40);
    decoded.link_count=read_le32(bytes+44);
    decoded.flags=read_le32(bytes+48);
    decoded.type=(nus_fs_node_type)read_le32(bytes+52);
    if (!nus_fs_metadata_validate(&decoded)) return NUS_FS_INODE_IO_CORRUPT;
    *metadata=decoded;
    *is_unused=0;
    return NUS_FS_INODE_IO_OK;
}

static nus_fs_inode_io_result scan_table(
    const nus_block_device *device, const nus_fs_superblock *sb,
    nus_fs_inode_table *table, uint8_t *scratch, size_t scratch_capacity,
    int populate, int *root_seen) {
    uint64_t block;
    *root_seen=0;
    for (block=0u;block<sb->inode_table_blocks;++block) {
        uint64_t lba=sb->inode_table_start+block;
        size_t offset;
        if (nus_block_device_read(device,lba,1u,scratch,scratch_capacity)
            != NUS_BLOCK_IO_OK) return NUS_FS_INODE_IO_DEVICE;
        for (offset=0u;offset<device->block_size;
             offset+=NUS_FS_INODE_DISK_RECORD_BYTES) {
            nus_fs_metadata metadata;
            int unused=0;
            nus_fs_inode_io_result result=nus_fs_inode_record_decode(
                scratch+offset,NUS_FS_INODE_DISK_RECORD_BYTES,
                &metadata,&unused);
            if (result!=NUS_FS_INODE_IO_OK) return result;
            if (!unused) {
                if (metadata.inode_number==sb->root_inode &&
                    metadata.type==NUS_FS_NODE_DIRECTORY) *root_seen=1;
                if (populate) {
                    nus_fs_inode_result inserted=
                        nus_fs_inode_table_insert(table,&metadata);
                    if (inserted==NUS_FS_INODE_FULL)
                        return NUS_FS_INODE_IO_TABLE_FULL;
                    if (inserted!=NUS_FS_INODE_OK)
                        return NUS_FS_INODE_IO_CORRUPT;
                }
            }
        }
    }
    return NUS_FS_INODE_IO_OK;
}

nus_fs_inode_io_result nus_fs_inode_table_load(
    const nus_block_device *device, const nus_fs_superblock *sb,
    nus_fs_inode_table *table, uint8_t *scratch, size_t scratch_capacity) {
    uint64_t record_count;
    int root_seen=0;
    nus_fs_inode_io_result result;
    if (device==0 || sb==0 || table==0 || table->slots==0 ||
        table->capacity==0u || scratch==0)
        return NUS_FS_INODE_IO_INVALID;
    if (nus_fs_superblock_validate(sb)!=NUS_FS_SB_OK ||
        device->block_size!=sb->block_size ||
        sb->inode_table_start>=device->total_blocks ||
        sb->inode_table_blocks>device->total_blocks-sb->inode_table_start)
        return NUS_FS_INODE_IO_RANGE;
    if (device->block_size<NUS_FS_INODE_DISK_RECORD_BYTES ||
        device->block_size%NUS_FS_INODE_DISK_RECORD_BYTES!=0u ||
        scratch_capacity<device->block_size)
        return NUS_FS_INODE_IO_BUFFER_SMALL;
    record_count=sb->inode_table_blocks*
        ((uint64_t)device->block_size/NUS_FS_INODE_DISK_RECORD_BYTES);
    if (record_count<table->capacity && table->capacity-record_count>0u) {
        /* A smaller on-disk table is valid; excess caller slots stay unused. */
    }
    result=scan_table(device,sb,table,scratch,scratch_capacity,0,&root_seen);
    if (result!=NUS_FS_INODE_IO_OK) return result;
    if (!root_seen) return NUS_FS_INODE_IO_ROOT_MISSING;
    if (nus_fs_inode_table_init(table,table->slots,table->capacity)
        !=NUS_FS_INODE_OK) return NUS_FS_INODE_IO_INVALID;
    result=scan_table(device,sb,table,scratch,scratch_capacity,1,&root_seen);
    if (result!=NUS_FS_INODE_IO_OK ||
        nus_fs_inode_table_find(table,sb->root_inode)==0) {
        (void)nus_fs_inode_table_init(table,table->slots,table->capacity);
        return result==NUS_FS_INODE_IO_OK
            ? NUS_FS_INODE_IO_ROOT_MISSING : result;
    }
    return NUS_FS_INODE_IO_OK;
}
