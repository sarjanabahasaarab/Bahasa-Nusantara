#include "09-fs-superblock-v2.h"
#include <string.h>
static uint32_t rd32(const uint8_t*p){return(uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t rd64(const uint8_t*p){return(uint64_t)rd32(p)|((uint64_t)rd32(p+4)<<32);}
static void wr32(uint8_t*p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
static void wr64(uint8_t*p,uint64_t v){wr32(p,(uint32_t)v);wr32(p+4,(uint32_t)(v>>32));}
static int overlap(uint64_t a,uint64_t an,uint64_t b,uint64_t bn){return a<b+bn&&b<a+an;}
nus_fs_superblock_v2_result nus_fs_superblock_v2_validate(const nus_fs_superblock_v2*s){
 uint64_t bits;int has_dir;
 if(!s)return NUS_FS_SB_V2_INVALID;
 if(s->format_version!=2u||s->superblock_bytes!=128u)return NUS_FS_SB_V2_BAD_VERSION;
 if(s->block_size<512u||s->block_size>65536u||(s->block_size&(s->block_size-1u)))return NUS_FS_SB_V2_BAD_BLOCK_SIZE;
 if(s->inode_record_version!=2u||s->inode_record_bytes!=80u||s->extent_record_version!=1u||s->extent_record_bytes!=24u)return NUS_FS_SB_V2_BAD_RECORD_FORMAT;
 if(s->total_blocks<4u||!s->bitmap_start||!s->bitmap_blocks||!s->inode_table_start||!s->inode_table_blocks||!s->root_inode)return NUS_FS_SB_V2_BAD_LAYOUT;
 if(s->bitmap_start>=s->total_blocks||s->bitmap_blocks>s->total_blocks-s->bitmap_start||s->inode_table_start>=s->total_blocks||s->inode_table_blocks>s->total_blocks-s->inode_table_start)return NUS_FS_SB_V2_BAD_LAYOUT;
 if(overlap(s->bitmap_start,s->bitmap_blocks,s->inode_table_start,s->inode_table_blocks)||s->inode_table_start+s->inode_table_blocks>s->data_start||s->bitmap_start+s->bitmap_blocks>s->data_start||s->data_start>=s->total_blocks)return NUS_FS_SB_V2_BAD_LAYOUT;
 if(s->bitmap_blocks>UINT64_MAX/s->block_size/8u)return NUS_FS_SB_V2_BAD_LAYOUT;
 bits=s->bitmap_blocks*(uint64_t)s->block_size*8u;if(bits<s->total_blocks)return NUS_FS_SB_V2_BAD_LAYOUT;
 has_dir=s->directory_table_start!=0u||s->directory_table_blocks!=0u;
 if(has_dir){
  if(!s->directory_table_start||!s->directory_table_blocks||s->directory_record_version!=2u||s->directory_record_bytes!=88u||s->directory_table_start>=s->total_blocks||s->directory_table_blocks>s->total_blocks-s->directory_table_start||s->directory_table_start+s->directory_table_blocks>s->data_start||overlap(s->directory_table_start,s->directory_table_blocks,s->bitmap_start,s->bitmap_blocks)||overlap(s->directory_table_start,s->directory_table_blocks,s->inode_table_start,s->inode_table_blocks))return NUS_FS_SB_V2_BAD_LAYOUT;
 }else if(s->directory_record_version||s->directory_record_bytes)return NUS_FS_SB_V2_BAD_RECORD_FORMAT;
 if(s->feature_flags)return NUS_FS_SB_V2_UNSUPPORTED_FEATURE;
 return NUS_FS_SB_V2_OK;
}
nus_fs_superblock_v2_result nus_fs_superblock_v2_decode(const uint8_t*b,size_t n,nus_fs_superblock_v2*out){
 static const uint8_t magic[8]={'N','U','S','F','S','0','0','2'};nus_fs_superblock_v2 s;
 if(!b||!out||n<128u)return NUS_FS_SB_V2_INVALID;if(memcmp(b,magic,8u))return NUS_FS_SB_V2_BAD_MAGIC;
 for(size_t i=124u;i<128u;++i)if(b[i])return NUS_FS_SB_V2_BAD_RESERVED;
 s.format_version=rd32(b+8);s.superblock_bytes=rd32(b+12);s.block_size=rd32(b+16);s.inode_record_version=rd32(b+20);s.inode_record_bytes=rd32(b+24);s.extent_record_version=rd32(b+28);s.extent_record_bytes=rd32(b+32);s.total_blocks=rd64(b+36);s.bitmap_start=rd64(b+44);s.bitmap_blocks=rd64(b+52);s.inode_table_start=rd64(b+60);s.inode_table_blocks=rd64(b+68);s.data_start=rd64(b+76);s.root_inode=rd64(b+84);s.feature_flags=rd64(b+92);s.directory_record_version=rd32(b+100);s.directory_record_bytes=rd32(b+104);s.directory_table_start=rd64(b+108);s.directory_table_blocks=rd64(b+116);
 {nus_fs_superblock_v2_result r=nus_fs_superblock_v2_validate(&s);if(r!=NUS_FS_SB_V2_OK)return r;}*out=s;return NUS_FS_SB_V2_OK;
}
nus_fs_superblock_v2_result nus_fs_superblock_v2_encode(const nus_fs_superblock_v2*s,uint8_t*b,size_t n){
 static const uint8_t magic[8]={'N','U','S','F','S','0','0','2'};nus_fs_superblock_v2_result r;if(!b||n<128u)return NUS_FS_SB_V2_INVALID;r=nus_fs_superblock_v2_validate(s);if(r!=NUS_FS_SB_V2_OK)return r;
 memset(b,0,128u);memcpy(b,magic,8u);wr32(b+8,s->format_version);wr32(b+12,s->superblock_bytes);wr32(b+16,s->block_size);wr32(b+20,s->inode_record_version);wr32(b+24,s->inode_record_bytes);wr32(b+28,s->extent_record_version);wr32(b+32,s->extent_record_bytes);wr64(b+36,s->total_blocks);wr64(b+44,s->bitmap_start);wr64(b+52,s->bitmap_blocks);wr64(b+60,s->inode_table_start);wr64(b+68,s->inode_table_blocks);wr64(b+76,s->data_start);wr64(b+84,s->root_inode);wr64(b+92,s->feature_flags);wr32(b+100,s->directory_record_version);wr32(b+104,s->directory_record_bytes);wr64(b+108,s->directory_table_start);wr64(b+116,s->directory_table_blocks);return NUS_FS_SB_V2_OK;
}
