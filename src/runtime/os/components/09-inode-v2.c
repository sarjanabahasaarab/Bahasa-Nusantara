#include "09-inode-v2.h"
#include <string.h>

static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
    p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void put64(uint8_t *p, uint64_t v) {
    for (unsigned i=0u;i<8u;++i) p[i]=(uint8_t)(v>>(i*8u));
}
static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static uint64_t get64(const uint8_t *p) {
    uint64_t v=0u;
    for (unsigned i=0u;i<8u;++i) v|=(uint64_t)p[i]<<(i*8u);
    return v;
}
static int zero_bytes(const uint8_t *p,size_t n) {
    for (size_t i=0u;i<n;++i) if (p[i]!=0u) return 0;
    return 1;
}
static int valid_extent_reference(const nus_fs_inode_v2 *inode) {
    const nus_fs_metadata *m=&inode->metadata;
    if (inode->extent_map_blocks==0u)
        return inode->extent_map_lba==0u;
    if (inode->extent_map_lba==0u ||
        inode->extent_map_blocks>UINT64_MAX-inode->extent_map_lba)
        return 0;
    if (m->type!=NUS_FS_NODE_REGULAR) return 0;
    return 1;
}

nus_fs_inode_v2_result nus_fs_inode_v2_encode(
    const nus_fs_inode_v2 *inode,uint8_t *bytes,size_t length) {
    const nus_fs_metadata *m;
    if (inode==0 || bytes==0) return NUS_FS_INODE_V2_INVALID;
    if (length<NUS_FS_INODE_V2_RECORD_BYTES)
        return NUS_FS_INODE_V2_BUFFER_SMALL;
    m=&inode->metadata;
    if (!nus_fs_metadata_validate(m) || !valid_extent_reference(inode))
        return NUS_FS_INODE_V2_INVALID;
    memset(bytes,0,NUS_FS_INODE_V2_RECORD_BYTES);
    put64(bytes,m->inode_number);
    put64(bytes+8,m->size_bytes);
    put64(bytes+16,m->created_ns);
    put64(bytes+24,m->modified_ns);
    put32(bytes+32,m->owner_id);
    put32(bytes+36,m->group_id);
    put32(bytes+40,m->permissions);
    put32(bytes+44,m->link_count);
    put32(bytes+48,m->flags);
    put32(bytes+52,(uint32_t)m->type);
    put64(bytes+56,inode->extent_map_lba);
    put64(bytes+64,inode->extent_map_blocks);
    put32(bytes+72,NUS_FS_INODE_V2_VERSION);
    return NUS_FS_INODE_V2_OK;
}

nus_fs_inode_v2_result nus_fs_inode_v2_decode(
    const uint8_t *bytes,size_t length,nus_fs_inode_v2 *inode) {
    nus_fs_inode_v2 decoded;
    if (bytes==0 || inode==0) return NUS_FS_INODE_V2_INVALID;
    if (length<NUS_FS_INODE_V2_RECORD_BYTES)
        return NUS_FS_INODE_V2_BUFFER_SMALL;
    if (zero_bytes(bytes,NUS_FS_INODE_V2_RECORD_BYTES)) {
        memset(inode,0,sizeof *inode);
        return NUS_FS_INODE_V2_OK;
    }
    if (get32(bytes+72)!=NUS_FS_INODE_V2_VERSION ||
        !zero_bytes(bytes+76,4u)) return NUS_FS_INODE_V2_CORRUPT;
    decoded.metadata.inode_number=get64(bytes);
    decoded.metadata.size_bytes=get64(bytes+8);
    decoded.metadata.created_ns=get64(bytes+16);
    decoded.metadata.modified_ns=get64(bytes+24);
    decoded.metadata.owner_id=get32(bytes+32);
    decoded.metadata.group_id=get32(bytes+36);
    decoded.metadata.permissions=get32(bytes+40);
    decoded.metadata.link_count=get32(bytes+44);
    decoded.metadata.flags=get32(bytes+48);
    decoded.metadata.type=(nus_fs_node_type)get32(bytes+52);
    decoded.extent_map_lba=get64(bytes+56);
    decoded.extent_map_blocks=get64(bytes+64);
    if (!nus_fs_metadata_validate(&decoded.metadata))
        return NUS_FS_INODE_V2_CORRUPT;
    if (!valid_extent_reference(&decoded)) return NUS_FS_INODE_V2_RANGE;
    *inode=decoded;
    return NUS_FS_INODE_V2_OK;
}
