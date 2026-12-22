#include <assert.h>
#include <stdint.h>
#include "../../src/runtime/os/components/09-fs-layout.h"

int main(void) {
    nus_block_device device={0,128u,512u,0,0};
    nus_fs_superblock sb={1u,512u,128u,4u,4u,16u,1u,0u};
    nus_fs_layout layout={0u,1u,1u};

    assert(nus_fs_layout_validate(&device,&sb,&layout)==NUS_FS_LAYOUT_OK);

    layout.bitmap_lba=4u;
    assert(nus_fs_layout_validate(&device,&sb,&layout)==NUS_FS_LAYOUT_OVERLAP);

    layout.bitmap_lba=15u;
    assert(nus_fs_layout_validate(&device,&sb,&layout)==NUS_FS_LAYOUT_OUT_OF_RANGE);

    layout.bitmap_lba=1u;
    layout.bitmap_blocks=0u;
    assert(nus_fs_layout_validate(&device,&sb,&layout)==NUS_FS_LAYOUT_BITMAP_CAPACITY);

    layout.bitmap_blocks=1u;
    layout.superblock_lba=1u;
    assert(nus_fs_layout_validate(&device,&sb,&layout)==NUS_FS_LAYOUT_OVERLAP);

    layout.superblock_lba=0u;
    device.block_size=1024u;
    assert(nus_fs_layout_validate(&device,&sb,&layout)==NUS_FS_LAYOUT_DEVICE_MISMATCH);

    device.block_size=512u;
    sb.total_blocks=129u;
    assert(nus_fs_layout_validate(&device,&sb,&layout)==NUS_FS_LAYOUT_DEVICE_MISMATCH);

    sb.total_blocks=128u;
    layout.bitmap_lba=127u;
    layout.bitmap_blocks=2u;
    assert(nus_fs_layout_validate(&device,&sb,&layout)==NUS_FS_LAYOUT_OUT_OF_RANGE);

    return 0;
}
