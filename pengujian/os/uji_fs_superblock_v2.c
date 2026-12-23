#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-fs-superblock-v2.h"

int main(void) {
    nus_fs_superblock_v2 s={2u,128u,512u,2u,80u,1u,24u,
        4096u,1u,1u,2u,4u,6u,1u,0u};
    nus_fs_superblock_v2 decoded;
    uint8_t bytes[128];
    memset(bytes,0xA5,sizeof bytes);
    assert(nus_fs_superblock_v2_encode(&s,bytes,sizeof bytes)==NUS_FS_SB_V2_OK);
    assert(nus_fs_superblock_v2_decode(bytes,sizeof bytes,&decoded)==NUS_FS_SB_V2_OK);
    assert(decoded.total_blocks==4096u && decoded.bitmap_start==1u);
    assert(decoded.inode_table_start==2u && decoded.inode_table_blocks==4u);
    assert(decoded.inode_record_version==2u && decoded.inode_record_bytes==80u);
    assert(decoded.extent_record_version==1u && decoded.extent_record_bytes==24u);
    {
        nus_fs_superblock_v2 before=decoded;
        bytes[127]=1u;
        assert(nus_fs_superblock_v2_decode(bytes,sizeof bytes,&decoded)==NUS_FS_SB_V2_BAD_RESERVED);
        assert(memcmp(&decoded,&before,sizeof before)==0);
    }
    bytes[127]=0u;
    s.inode_table_start=1u;
    assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
    s.inode_table_start=2u; s.data_start=5u;
    assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
    s.data_start=6u; s.bitmap_blocks=0u;
    assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_BAD_LAYOUT);
    s.bitmap_blocks=1u; s.feature_flags=1u;
    assert(nus_fs_superblock_v2_validate(&s)==NUS_FS_SB_V2_UNSUPPORTED_FEATURE);
    assert(nus_fs_superblock_v2_decode(bytes,127u,&decoded)==NUS_FS_SB_V2_INVALID);
    return 0;
}
