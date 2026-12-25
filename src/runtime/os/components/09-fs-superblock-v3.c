#include "09-fs-superblock-v3.h"
#include <string.h>
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t get64(const uint8_t *p){return (uint64_t)get32(p)|((uint64_t)get32(p+4u)<<32);}
static void put32(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
static void put64(uint8_t *p,uint64_t v){put32(p,(uint32_t)v);put32(p+4u,(uint32_t)(v>>32));}
static uint32_t crc32_bytes(const uint8_t *p,size_t n){uint32_t c=0xffffffffu;for(size_t i=0u;i<n;++i){c^=p[i];for(unsigned b=0u;b<8u;++b)c=(c>>1)^(0xedb88320u&(uint32_t)-(int32_t)(c&1u));}return ~c;}
static int all_zero(const uint8_t *p,size_t n){for(size_t i=0u;i<n;++i)if(p[i])return 0;return 1;}
nus_fs_superblock_v3_result nus_fs_superblock_v3_validate(const nus_fs_v3_format_layout *p){if(!p)return NUS_FS_SB_V3_INVALID;return nus_fs_v3_format_layout_validate(p)==NUS_FS_V3_PLAN_OK?NUS_FS_SB_V3_OK:NUS_FS_SB_V3_BAD_LAYOUT;}
nus_fs_superblock_v3_result nus_fs_superblock_v3_encode(const nus_fs_v3_format_layout *p,uint8_t *b,size_t cap){
 static const uint8_t magic[8]={'N','U','S','F','S','0','0','3'};
 if(!b||cap<NUS_FS_SUPERBLOCK_V3_BYTES)return NUS_FS_SB_V3_INVALID;
 if(nus_fs_superblock_v3_validate(p)!=NUS_FS_SB_V3_OK)return NUS_FS_SB_V3_BAD_LAYOUT;
 memset(b,0,NUS_FS_SUPERBLOCK_V3_BYTES);memcpy(b,magic,8u);
 put32(b+8u,NUS_FS_SUPERBLOCK_V3_VERSION);put32(b+12u,NUS_FS_SUPERBLOCK_V3_BYTES);
 put32(b+16u,p->block_size);put32(b+20u,NUS_FS_SUPERBLOCK_V3_INODE_VERSION);
 put32(b+24u,80u);put32(b+28u,NUS_FS_V3_DIRECTORY_RECORD_BYTES);
 put32(b+32u,NUS_FS_SUPERBLOCK_V3_JOURNAL_VERSION);
 put64(b+40u,p->total_blocks);put64(b+48u,p->root_inode);
 put64(b+56u,p->bitmap_start);put64(b+64u,p->bitmap_blocks);put64(b+72u,p->bitmap_bytes);
 put64(b+80u,p->inode_table_start);put64(b+88u,p->inode_table_blocks);
 put64(b+96u,p->directory_start);put64(b+104u,p->directory_blocks);put64(b+112u,p->directory_capacity);
 put64(b+120u,p->journal_start);put64(b+128u,p->journal_blocks);put64(b+136u,p->data_start);
 put32(b+144u,0u);put32(b+144u,crc32_bytes(b,NUS_FS_SUPERBLOCK_V3_BYTES));return NUS_FS_SB_V3_OK;
}
nus_fs_superblock_v3_result nus_fs_superblock_v3_decode(const uint8_t *b,size_t n,nus_fs_v3_format_layout *out){
 static const uint8_t magic[8]={'N','U','S','F','S','0','0','3'};
 uint8_t copy[NUS_FS_SUPERBLOCK_V3_BYTES];nus_fs_v3_format_layout x;uint32_t stored;
 if(!b||!out||n<NUS_FS_SUPERBLOCK_V3_BYTES)return NUS_FS_SB_V3_INVALID;
 if(memcmp(b,magic,8u))return NUS_FS_SB_V3_BAD_MAGIC;
 if(get32(b+8u)!=NUS_FS_SUPERBLOCK_V3_VERSION||get32(b+12u)!=NUS_FS_SUPERBLOCK_V3_BYTES||
 get32(b+16u)<512u||get32(b+16u)>65536u||get32(b+20u)!=NUS_FS_SUPERBLOCK_V3_INODE_VERSION||
 get32(b+24u)!=80u||get32(b+28u)!=NUS_FS_V3_DIRECTORY_RECORD_BYTES||
 get32(b+32u)!=NUS_FS_SUPERBLOCK_V3_JOURNAL_VERSION)return NUS_FS_SB_V3_BAD_VERSION;
 if(get32(b+36u)!=0u||!all_zero(b+148u,12u))return NUS_FS_SB_V3_BAD_RESERVED;
 memcpy(copy,b,sizeof copy);stored=get32(copy+144u);put32(copy+144u,0u);
 if(stored!=crc32_bytes(copy,sizeof copy))return NUS_FS_SB_V3_BAD_CHECKSUM;
 x.layout_version=NUS_FS_V3_LAYOUT_VERSION;x.block_size=get32(b+16u);
 x.total_blocks=get64(b+40u);x.root_inode=get64(b+48u);
 x.bitmap_start=get64(b+56u);x.bitmap_blocks=get64(b+64u);x.bitmap_bytes=get64(b+72u);
 x.inode_table_start=get64(b+80u);x.inode_table_blocks=get64(b+88u);
 x.directory_start=get64(b+96u);x.directory_blocks=get64(b+104u);x.directory_capacity=get64(b+112u);
 x.journal_start=get64(b+120u);x.journal_blocks=get64(b+128u);x.data_start=get64(b+136u);
 if(nus_fs_superblock_v3_validate(&x)!=NUS_FS_SB_V3_OK)return NUS_FS_SB_V3_BAD_LAYOUT;
 *out=x;return NUS_FS_SB_V3_OK;
}
