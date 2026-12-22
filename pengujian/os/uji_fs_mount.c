#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-fs-mount.h"

#define BLOCK_SIZE 512u
#define BLOCKS 128u

typedef struct {
    uint8_t bytes[BLOCK_SIZE * BLOCKS];
    int fail_read;
} mock_disk;

static int mock_read(void *context, uint64_t lba, uint64_t count, void *buffer) {
    mock_disk *disk = (mock_disk *)context;
    if (disk->fail_read || lba > BLOCKS || count > BLOCKS - lba) return -1;
    memcpy(buffer, disk->bytes + (size_t)lba * BLOCK_SIZE,
           (size_t)count * BLOCK_SIZE);
    return 0;
}

static int mock_write(void *context, uint64_t lba, uint64_t count,
                      const void *buffer) {
    mock_disk *disk = (mock_disk *)context;
    if (lba > BLOCKS || count > BLOCKS - lba) return -1;
    memcpy(disk->bytes + (size_t)lba * BLOCK_SIZE, buffer,
           (size_t)count * BLOCK_SIZE);
    return 0;
}

static void prepare_disk(mock_disk *disk, nus_block_device *device,
                         nus_fs_layout *layout) {
    nus_fs_superblock sb = {1u, BLOCK_SIZE, BLOCKS, 4u, 4u, 16u, 1u, 0u};
    uint8_t scratch[BLOCK_SIZE];
    uint8_t bitmap[BLOCKS / 8u] = {0u};
    nus_fs_block_bitmap allocator;
    uint64_t block;

    memset(disk, 0, sizeof(*disk));
    device->context = disk;
    device->total_blocks = BLOCKS;
    device->block_size = BLOCK_SIZE;
    device->read_blocks = mock_read;
    device->write_blocks = mock_write;
    layout->superblock_lba = 0u;
    layout->bitmap_lba = 1u;
    layout->bitmap_blocks = 1u;

    assert(nus_fs_superblock_write(device, 0u, &sb, scratch,
                                   sizeof(scratch)) == NUS_FS_SB_IO_OK);
    assert(nus_fs_block_bitmap_init(&allocator, bitmap, sizeof(bitmap),
                                    BLOCKS, sb.data_start) == NUS_FS_BITMAP_OK);
    /* The initializer reserves the metadata region and leaves data free. */
    for (block = 0u; block < sizeof(bitmap); ++block)
        disk->bytes[BLOCK_SIZE + (size_t)block] = bitmap[block];
}

int main(void) {
    mock_disk disk;
    nus_block_device device;
    nus_fs_layout layout;
    nus_fs_mount mounted;
    uint8_t bitmap[BLOCKS / 8u];
    uint8_t scratch[BLOCK_SIZE];

    prepare_disk(&disk, &device, &layout);
    memset(&mounted, 0xA5, sizeof(mounted));
    assert(nus_fs_mount_metadata(&device, &layout, bitmap, sizeof(bitmap),
                                 scratch, sizeof(scratch), &mounted) ==
           NUS_FS_MOUNT_OK);
    assert(mounted.mounted == 1);
    assert(mounted.superblock.total_blocks == BLOCKS);
    assert(mounted.allocator.bitmap == bitmap);
    assert(mounted.allocator.first_allocatable_block == 16u);
    assert(mounted.allocator.allocated_count == 16u);

    {
        uint64_t allocated;
        assert(nus_fs_block_allocate(&mounted.allocator, &allocated) ==
               NUS_FS_BITMAP_OK);
        assert(allocated == 16u);
        assert(nus_fs_block_is_allocated(&mounted.allocator, 16u));
    }

    /* A missing reserved bit makes the persisted bitmap invalid. */
    prepare_disk(&disk, &device, &layout);
    disk.bytes[BLOCK_SIZE] &= (uint8_t)~1u;
    memset(&mounted, 0x5A, sizeof(mounted));
    {
        nus_fs_mount before = mounted;
        assert(nus_fs_mount_metadata(&device, &layout, bitmap, sizeof(bitmap),
                                     scratch, sizeof(scratch), &mounted) ==
               NUS_FS_MOUNT_BITMAP_CORRUPT);
        assert(memcmp(&mounted, &before, sizeof(mounted)) == 0);
    }

    /* Invalid layout is rejected before the bitmap is loaded. */
    prepare_disk(&disk, &device, &layout);
    layout.bitmap_lba = 4u;
    assert(nus_fs_mount_metadata(&device, &layout, bitmap, sizeof(bitmap),
                                 scratch, sizeof(scratch), &mounted) ==
           NUS_FS_MOUNT_LAYOUT);

    /* Failed device read leaves the mount descriptor unchanged. */
    prepare_disk(&disk, &device, &layout);
    disk.fail_read = 1;
    memset(&mounted, 0x3C, sizeof(mounted));
    {
        nus_fs_mount before = mounted;
        assert(nus_fs_mount_metadata(&device, &layout, bitmap, sizeof(bitmap),
                                     scratch, sizeof(scratch), &mounted) ==
               NUS_FS_MOUNT_SUPERBLOCK);
        assert(memcmp(&mounted, &before, sizeof(mounted)) == 0);
    }
    return 0;
}
