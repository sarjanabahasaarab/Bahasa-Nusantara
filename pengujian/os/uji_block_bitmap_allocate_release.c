#include "../../src/runtime/os/components/09-block-bitmap.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void) {
    uint8_t bits[2];
    nus_fs_block_bitmap map;
    uint64_t block = UINT64_MAX;

    /* Blocks 0..8 are reserved; 9..15 are allocatable. */
    assert(nus_fs_block_bitmap_init(&map, bits, sizeof bits, 16u, 9u)
           == NUS_FS_BITMAP_OK);
    assert(map.allocated_count == 9u);
    for (uint64_t i = 0u; i < 9u; ++i)
        assert(nus_fs_block_is_allocated(&map, i));
    assert(nus_fs_block_is_allocated(&map, 16u) == 0);

    assert(nus_fs_block_allocate(&map, &block) == NUS_FS_BITMAP_OK);
    assert(block == 9u);
    assert(map.allocated_count == 10u);
    assert(nus_fs_block_is_allocated(&map, block));

    assert(nus_fs_block_release(&map, 0u) == NUS_FS_BITMAP_RESERVED);
    assert(nus_fs_block_release(&map, 9u) == NUS_FS_BITMAP_OK);
    assert(map.allocated_count == 9u);
    assert(nus_fs_block_release(&map, 9u) == NUS_FS_BITMAP_ALREADY_FREE);

    /* First-fit reuses the released data block, not a reserved block. */
    block = UINT64_MAX;
    assert(nus_fs_block_allocate(&map, &block) == NUS_FS_BITMAP_OK);
    assert(block == 9u);

    for (uint64_t expected = 10u; expected < 16u; ++expected) {
        assert(nus_fs_block_allocate(&map, &block) == NUS_FS_BITMAP_OK);
        assert(block == expected);
    }
    assert(nus_fs_block_allocate(&map, &block) == NUS_FS_BITMAP_NO_SPACE);
    assert(map.allocated_count == 16u);

    assert(nus_fs_block_release(&map, 16u) == NUS_FS_BITMAP_INVALID);
    assert(nus_fs_block_bitmap_init(&map, bits, sizeof bits, 16u, 17u)
           == NUS_FS_BITMAP_INVALID);
    assert(nus_fs_block_bitmap_init(&map, bits, 1u, 16u, 8u)
           == NUS_FS_BITMAP_INVALID);
    return 0;
}
