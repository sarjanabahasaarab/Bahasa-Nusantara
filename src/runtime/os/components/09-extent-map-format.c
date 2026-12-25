#include "09-extent-map-format.h"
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
static int add_overflow(uint64_t a,uint64_t b) { return b>UINT64_MAX-a; }

static int valid_map(const nus_fs_data_extent *e,size_t count) {
    uint64_t next=0u;
    if (e==0 || count==0u) return 0;
    for (size_t i=0u;i<count;++i) {
        if (e[i].block_count==0u || e[i].logical_block!=next ||
            add_overflow(e[i].logical_block,e[i].block_count) ||
            add_overflow(e[i].physical_lba,e[i].block_count)) return 0;
        next=e[i].logical_block+e[i].block_count;
        for (size_t j=0u;j<i;++j) {
            uint64_t a=e[i].physical_lba, ae=a+e[i].block_count;
            uint64_t b=e[j].physical_lba, be=b+e[j].block_count;
            if (a<be && b<ae) return 0;
        }
    }
    return 1;
}

nus_fs_extent_map_result nus_fs_extent_map_encode(
    const nus_fs_data_extent *extents,size_t count,
    uint8_t *bytes,size_t capacity,size_t *written) {
    static const uint8_t magic[8]={'N','U','S','E','X','T','0','1'};
    size_t required;
    if (bytes==0 || written==0 || !valid_map(extents,count))
        return NUS_FS_EXTENT_MAP_INVALID;
    if (count>(SIZE_MAX-NUS_FS_EXTENT_MAP_HEADER_BYTES)/
              NUS_FS_EXTENT_MAP_RECORD_BYTES)
        return NUS_FS_EXTENT_MAP_BUFFER_SMALL;
    required=NUS_FS_EXTENT_MAP_HEADER_BYTES+
             count*NUS_FS_EXTENT_MAP_RECORD_BYTES;
    if (capacity<required) return NUS_FS_EXTENT_MAP_BUFFER_SMALL;
    memset(bytes,0,required);
    memcpy(bytes,magic,sizeof magic);
    put32(bytes+8u,NUS_FS_EXTENT_MAP_VERSION);
    put32(bytes+12u,NUS_FS_EXTENT_MAP_RECORD_BYTES);
    put64(bytes+16u,(uint64_t)count);
    for (size_t i=0u;i<count;++i) {
        uint8_t *r=bytes+NUS_FS_EXTENT_MAP_HEADER_BYTES+
                   i*NUS_FS_EXTENT_MAP_RECORD_BYTES;
        put64(r,extents[i].logical_block);
        put64(r+8u,extents[i].physical_lba);
        put64(r+16u,extents[i].block_count);
    }
    *written=required;
    return NUS_FS_EXTENT_MAP_OK;
}

nus_fs_extent_map_result nus_fs_extent_map_decode(
    const uint8_t *bytes,size_t length,
    nus_fs_data_extent *extents,size_t capacity,size_t *count_out) {
    static const uint8_t magic[8]={'N','U','S','E','X','T','0','1'};
    uint64_t count64;
    size_t count,required;
    if (bytes==0 || extents==0 || count_out==0 ||
        length<NUS_FS_EXTENT_MAP_HEADER_BYTES)
        return NUS_FS_EXTENT_MAP_INVALID;
    if (memcmp(bytes,magic,sizeof magic)!=0 ||
        get32(bytes+8u)!=NUS_FS_EXTENT_MAP_VERSION ||
        get32(bytes+12u)!=NUS_FS_EXTENT_MAP_RECORD_BYTES)
        return NUS_FS_EXTENT_MAP_CORRUPT;
    count64=get64(bytes+16u);
    if (count64==0u || count64>(uint64_t)SIZE_MAX)
        return NUS_FS_EXTENT_MAP_CORRUPT;
    count=(size_t)count64;
    if (count>(SIZE_MAX-NUS_FS_EXTENT_MAP_HEADER_BYTES)/
              NUS_FS_EXTENT_MAP_RECORD_BYTES)
        return NUS_FS_EXTENT_MAP_CORRUPT;
    required=NUS_FS_EXTENT_MAP_HEADER_BYTES+
             count*NUS_FS_EXTENT_MAP_RECORD_BYTES;
    if (length<required) return NUS_FS_EXTENT_MAP_CORRUPT;
    if (capacity<count) return NUS_FS_EXTENT_MAP_CAPACITY;
    for (size_t i=0u;i<count;++i) {
        const uint8_t *r=bytes+NUS_FS_EXTENT_MAP_HEADER_BYTES+
                         i*NUS_FS_EXTENT_MAP_RECORD_BYTES;
        extents[i].logical_block=get64(r);
        extents[i].physical_lba=get64(r+8u);
        extents[i].block_count=get64(r+16u);
    }
    if (!valid_map(extents,count)) {
        memset(extents,0,count*sizeof *extents);
        return NUS_FS_EXTENT_MAP_CORRUPT;
    }
    *count_out=count;
    return NUS_FS_EXTENT_MAP_OK;
}
