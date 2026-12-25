#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-format-v2-plan.h"

int main(void) {
    nus_fs_superblock_v2 sb, before;
    uint64_t bitmap_bytes = 0u;
    memset(&sb, 0xA5, sizeof sb);
    before = sb;
    assert(nus_fs_v2_format_plan_create(128u, 512u, 4u, 1u,
        &sb, &bitmap_bytes) == NUS_FS_V2_FORMAT_PLAN_OK);
    assert(bitmap_bytes == 16u);
    assert(sb.format_version == 2u && sb.block_size == 512u);
    assert(sb.bitmap_start == 1u && sb.bitmap_blocks == 1u);
    assert(sb.inode_table_start == 2u && sb.inode_table_blocks == 4u);
    assert(sb.data_start == 6u && sb.root_inode == 1u);
    assert(nus_fs_superblock_v2_validate(&sb) == NUS_FS_SB_V2_OK);

    assert(nus_fs_v2_format_plan_create(128u, 4096u, 2u, 7u,
        &sb, &bitmap_bytes) == NUS_FS_V2_FORMAT_PLAN_OK);
    assert(bitmap_bytes == 16u && sb.block_size == 4096u);
    assert(sb.data_start == 4u && sb.root_inode == 7u);

    before = sb;
    {
        uint64_t old_bitmap_bytes = bitmap_bytes;
        assert(nus_fs_v2_format_plan_create(3u, 512u, 1u, 1u,
            &sb, &bitmap_bytes) == NUS_FS_V2_FORMAT_PLAN_TOO_SMALL);
        assert(memcmp(&sb, &before, sizeof sb) == 0);
        assert(bitmap_bytes == old_bitmap_bytes);
    }
    assert(nus_fs_v2_format_plan_create(128u, 1000u, 1u, 1u,
        &sb, &bitmap_bytes) == NUS_FS_V2_FORMAT_PLAN_INVALID);
    before = sb;
    {
        uint64_t old_bitmap_bytes = bitmap_bytes;
        assert(nus_fs_v2_format_plan_create(UINT64_MAX, 512u, 1u, 1u,
            &sb, &bitmap_bytes) == NUS_FS_V2_FORMAT_PLAN_OVERFLOW);
        assert(memcmp(&sb, &before, sizeof sb) == 0);
        assert(bitmap_bytes == old_bitmap_bytes);
    }
    assert(nus_fs_v2_format_plan_create(128u, 512u, 0u, 1u,
        &sb, &bitmap_bytes) == NUS_FS_V2_FORMAT_PLAN_INVALID);
    assert(nus_fs_v2_format_plan_create(128u, 512u, 1u, 0u,
        &sb, &bitmap_bytes) == NUS_FS_V2_FORMAT_PLAN_INVALID);
    return 0;
}
