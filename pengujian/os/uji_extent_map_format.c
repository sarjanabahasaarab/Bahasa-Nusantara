#include "../../src/runtime/os/components/09-extent-map-format.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void) {
    nus_fs_data_extent source[2]={{0u,20u,2u},{2u,40u,1u}};
    nus_fs_data_extent decoded[2]={{0}};
    uint8_t bytes[128];
    size_t written=0u,count=99u;
    assert(nus_fs_extent_map_encode(source,2u,bytes,sizeof bytes,&written)
           ==NUS_FS_EXTENT_MAP_OK);
    assert(written==NUS_FS_EXTENT_MAP_HEADER_BYTES+2u*NUS_FS_EXTENT_MAP_RECORD_BYTES);
    assert(nus_fs_extent_map_decode(bytes,written,decoded,2u,&count)
           ==NUS_FS_EXTENT_MAP_OK);
    assert(count==2u && decoded[1].physical_lba==40u &&
           decoded[1].logical_block==2u && decoded[1].block_count==1u);
    assert(nus_fs_extent_map_encode(source,2u,bytes,10u,&written)
           ==NUS_FS_EXTENT_MAP_BUFFER_SMALL);
    assert(nus_fs_extent_map_decode(bytes,written,decoded,1u,&count)
           ==NUS_FS_EXTENT_MAP_CAPACITY);
    {
        uint8_t bad[128];
        memcpy(bad,bytes,sizeof bad);
        bad[0]='X';
        assert(nus_fs_extent_map_decode(bad,written,decoded,2u,&count)
               ==NUS_FS_EXTENT_MAP_CORRUPT);
    }
    {
        nus_fs_data_extent gap[2]={{0u,20u,1u},{2u,40u,1u}};
        assert(nus_fs_extent_map_encode(gap,2u,bytes,sizeof bytes,&written)
               ==NUS_FS_EXTENT_MAP_INVALID);
    }
    {
        nus_fs_data_extent overlap[2]={{0u,20u,2u},{2u,21u,1u}};
        assert(nus_fs_extent_map_encode(overlap,2u,bytes,sizeof bytes,&written)
               ==NUS_FS_EXTENT_MAP_INVALID);
    }
    {
        uint8_t corrupt[128];
        assert(nus_fs_extent_map_encode(source,2u,corrupt,sizeof corrupt,&written)
               ==NUS_FS_EXTENT_MAP_OK);
        corrupt[24u+16u]=0u; /* zero block_count in first extent */
        memset(decoded,0xA5,sizeof decoded);
        assert(nus_fs_extent_map_decode(corrupt,written,decoded,2u,&count)
               ==NUS_FS_EXTENT_MAP_CORRUPT);
        assert(decoded[0].block_count==0u && decoded[1].block_count==0u);
    }
    return 0;
}
