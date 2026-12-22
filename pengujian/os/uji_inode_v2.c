#include "../../src/runtime/os/components/09-inode-v2.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void) {
    nus_fs_inode_v2 source = {
        {7u,4096u,10u,20u,100u,100u,0644u,1u,0u,NUS_FS_NODE_REGULAR},
        900u,3u
    };
    nus_fs_inode_v2 decoded;
    uint8_t bytes[NUS_FS_INODE_V2_RECORD_BYTES];
    assert(nus_fs_inode_v2_encode(&source,bytes,sizeof bytes)==NUS_FS_INODE_V2_OK);
    assert(nus_fs_inode_v2_decode(bytes,sizeof bytes,&decoded)==NUS_FS_INODE_V2_OK);
    assert(decoded.metadata.inode_number==7u);
    assert(decoded.extent_map_lba==900u && decoded.extent_map_blocks==3u);

    assert(nus_fs_inode_v2_decode(bytes,79u,&decoded)==NUS_FS_INODE_V2_BUFFER_SMALL);
    {
        nus_fs_inode_v2 directory = {
            {8u,0u,10u,20u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY},
            900u,1u
        };
        assert(nus_fs_inode_v2_encode(&directory,bytes,sizeof bytes)
               ==NUS_FS_INODE_V2_INVALID);
    }
    {
        nus_fs_inode_v2 overflow = source;
        overflow.extent_map_lba=UINT64_MAX-1u;
        overflow.extent_map_blocks=3u;
        assert(nus_fs_inode_v2_encode(&overflow,bytes,sizeof bytes)
               ==NUS_FS_INODE_V2_INVALID);
    }
    {
        nus_fs_inode_v2 empty = {
            {9u,0u,1u,1u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},
            0u,0u
        };
        assert(nus_fs_inode_v2_encode(&empty,bytes,sizeof bytes)==NUS_FS_INODE_V2_OK);
        bytes[72]=1u;
        assert(nus_fs_inode_v2_decode(bytes,sizeof bytes,&decoded)
               ==NUS_FS_INODE_V2_CORRUPT);
    }
    return 0;
}
