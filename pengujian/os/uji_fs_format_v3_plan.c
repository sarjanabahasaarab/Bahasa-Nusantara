#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-format-v3-plan.h"

int main(void) {
    nus_fs_v3_format_layout layout, before;
    memset(&layout, 0xA5, sizeof layout);
    assert(nus_fs_v3_format_plan_create(4096u, 512u, 8u, 12u, 1u,
        &layout) == NUS_FS_V3_PLAN_OK);
    assert(layout.layout_version == 3u);
    assert(layout.bitmap_start == 1u && layout.bitmap_blocks == 1u);
    assert(layout.inode_table_start == 2u && layout.inode_table_blocks == 8u);
    assert(layout.directory_start == 10u && layout.directory_blocks == 11u);
    assert(layout.directory_capacity == 64u);
    assert(layout.journal_start == 21u && layout.journal_blocks == 12u);
    assert(layout.data_start == 33u);
    assert(nus_fs_v3_format_layout_validate(&layout) == NUS_FS_V3_PLAN_OK);

    assert(nus_fs_v3_format_plan_create(4096u, 4096u, 2u, 12u, 9u,
        &layout) == NUS_FS_V3_PLAN_OK);
    assert(layout.bitmap_bytes == 512u && layout.bitmap_blocks == 1u);
    assert(layout.directory_blocks == 11u && layout.directory_capacity == 512u);
    assert(layout.journal_blocks == 12u);
    assert(nus_fs_v3_format_layout_validate(&layout) == NUS_FS_V3_PLAN_OK);

    before = layout;
    assert(nus_fs_v3_format_plan_create(4096u, 512u, 1u, 11u, 1u,
        &layout) == NUS_FS_V3_PLAN_INVALID);
    assert(memcmp(&layout, &before, sizeof layout) == 0);
    assert(nus_fs_v3_format_plan_create(4096u, 1000u, 1u, 12u, 1u,
        &layout) == NUS_FS_V3_PLAN_INVALID);
    assert(nus_fs_v3_format_plan_create(3u, 512u, 1u, 12u, 1u,
        &layout) == NUS_FS_V3_PLAN_TOO_SMALL);
    assert(nus_fs_v3_format_plan_create(UINT64_MAX, 512u, 1u, 12u, 1u,
        &layout) == NUS_FS_V3_PLAN_OVERFLOW);
    assert(memcmp(&layout, &before, sizeof layout) == 0);
    assert(nus_fs_v3_format_plan_create(4096u, 512u, 0u, 12u, 1u,
        &layout) == NUS_FS_V3_PLAN_INVALID);
    assert(nus_fs_v3_format_plan_create(4096u, 512u, 1u, 12u, 0u,
        &layout) == NUS_FS_V3_PLAN_INVALID);

    before = layout;
    before.directory_start++;
    assert(nus_fs_v3_format_layout_validate(&before) == NUS_FS_V3_PLAN_LAYOUT);
    return 0;
}
