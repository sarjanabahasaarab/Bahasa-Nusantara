#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-inode-extent-map-io.h"

#define BS 512u
#define NB 16u
typedef struct { uint8_t bytes[NB * BS]; } disk_t;
static int rd(void *ctx, uint64_t lba, uint64_t n, void *out) {
    disk_t *d = (disk_t *)ctx;
    if (lba > NB || n > NB - lba) return -1;
    memcpy(out, d->bytes + (size_t)lba * BS, (size_t)n * BS);
    return 0;
}
static int wr(void *ctx, uint64_t lba, uint64_t n, const void *in) {
    disk_t *d = (disk_t *)ctx;
    if (lba > NB || n > NB - lba) return -1;
    memcpy(d->bytes + (size_t)lba * BS, in, (size_t)n * BS);
    return 0;
}
int main(void) {
    disk_t disk = {{0}};
    nus_block_device dev = {&disk, NB, BS, rd, wr};
    nus_fs_data_extent source[2] = {{0u, 8u, 2u}, {2u, 12u, 1u}};
    nus_fs_data_extent loaded[2] = {{0}};
    nus_fs_inode_v2 inode = {{7u, 1536u, 1u, 1u, 1u, 1u, 0644u, 1u, 0u,
                              NUS_FS_NODE_REGULAR}, 2u, 1u};
    uint8_t buffer[2u * BS];
    size_t count = 0u;
    uint64_t blocks = 0u, stored = 0u;
    assert(nus_fs_extent_map_store(&dev, 2u, source, 2u, buffer,
        sizeof buffer, &stored) == NUS_FS_EXTENT_IO_OK);
    assert(stored == 1u);
    assert(nus_fs_inode_extent_map_load(&dev, &inode, buffer, sizeof buffer,
        loaded, 2u, &count, &blocks) == NUS_FS_INODE_EXTENT_IO_OK);
    assert(count == 2u && blocks == 1u && loaded[1].physical_lba == 12u);
    inode.extent_map_blocks = 2u;
    assert(nus_fs_inode_extent_map_load(&dev, &inode, buffer, sizeof buffer,
        loaded, 2u, &count, &blocks) == NUS_FS_INODE_EXTENT_IO_CORRUPT);
    inode.extent_map_blocks = 1u;
    inode.extent_map_lba = NB;
    assert(nus_fs_inode_extent_map_load(&dev, &inode, buffer, sizeof buffer,
        loaded, 2u, &count, &blocks) == NUS_FS_INODE_EXTENT_IO_RANGE);
    inode.extent_map_lba = 0u;
    inode.extent_map_blocks = 0u;
    inode.metadata.size_bytes = 0u;
    assert(nus_fs_inode_extent_map_load(&dev, &inode, buffer, sizeof buffer,
        loaded, 2u, &count, &blocks) == NUS_FS_INODE_EXTENT_IO_OK);
    assert(count == 0u && blocks == 0u);
    return 0;
}
