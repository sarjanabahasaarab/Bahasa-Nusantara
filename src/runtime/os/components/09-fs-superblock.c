#include "09-fs-superblock.h"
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

nus_fs_superblock_result nus_fs_superblock_validate(
    const nus_fs_superblock *sb) {
    uint64_t inode_end;
    if (sb == 0) return NUS_FS_SB_INVALID;
    if (sb->format_version != NUS_FS_SUPERBLOCK_VERSION)
        return NUS_FS_SB_BAD_VERSION;
    if (sb->block_size < 512u || sb->block_size > 65536u ||
        (sb->block_size & (sb->block_size - 1u)) != 0u)
        return NUS_FS_SB_BAD_BLOCK_SIZE;
    if (sb->total_blocks < 3u || sb->inode_table_start == 0u ||
        sb->inode_table_blocks == 0u || sb->root_inode == 0u)
        return NUS_FS_SB_BAD_LAYOUT;
    if (sb->inode_table_start >= sb->total_blocks ||
        sb->inode_table_blocks > sb->total_blocks - sb->inode_table_start)
        return NUS_FS_SB_BAD_LAYOUT;
    inode_end = sb->inode_table_start + sb->inode_table_blocks;
    if (sb->data_start < inode_end || sb->data_start >= sb->total_blocks)
        return NUS_FS_SB_BAD_LAYOUT;
    if (sb->feature_flags != 0u) return NUS_FS_SB_UNSUPPORTED_FEATURE;
    return NUS_FS_SB_OK;
}

nus_fs_superblock_result nus_fs_superblock_decode(
    const uint8_t *bytes, size_t length, nus_fs_superblock *output) {
    static const uint8_t magic[8]={'N','U','S','F','S','0','0','1'};
    nus_fs_superblock decoded;
    nus_fs_superblock_result result;
    if (bytes == 0 || output == 0) return NUS_FS_SB_INVALID;
    if (length < NUS_FS_SUPERBLOCK_BYTES) return NUS_FS_SB_INVALID;
    if (memcmp(bytes,magic,sizeof magic)!=0) return NUS_FS_SB_BAD_MAGIC;
    decoded.format_version=read_le32(bytes+8);
    decoded.block_size=read_le32(bytes+12);
    decoded.total_blocks=read_le64(bytes+16);
    decoded.inode_table_start=read_le64(bytes+24);
    decoded.inode_table_blocks=read_le64(bytes+32);
    decoded.data_start=read_le64(bytes+40);
    decoded.root_inode=read_le64(bytes+48);
    decoded.feature_flags=read_le64(bytes+56);
    result=nus_fs_superblock_validate(&decoded);
    if(result!=NUS_FS_SB_OK) return result;
    *output=decoded;
    return NUS_FS_SB_OK;
}

nus_fs_superblock_result nus_fs_superblock_encode(
    const nus_fs_superblock *sb, uint8_t *bytes, size_t length) {
    static const uint8_t magic[8]={'N','U','S','F','S','0','0','1'};
    nus_fs_superblock_result result;
    if(bytes==0 || length<NUS_FS_SUPERBLOCK_BYTES) return NUS_FS_SB_INVALID;
    result=nus_fs_superblock_validate(sb);
    if(result!=NUS_FS_SB_OK) return result;
    memset(bytes,0,NUS_FS_SUPERBLOCK_BYTES);
    memcpy(bytes,magic,sizeof magic);
    write_le32(bytes+8,sb->format_version);
    write_le32(bytes+12,sb->block_size);
    write_le64(bytes+16,sb->total_blocks);
    write_le64(bytes+24,sb->inode_table_start);
    write_le64(bytes+32,sb->inode_table_blocks);
    write_le64(bytes+40,sb->data_start);
    write_le64(bytes+48,sb->root_inode);
    write_le64(bytes+56,sb->feature_flags);
    return NUS_FS_SB_OK;
}
