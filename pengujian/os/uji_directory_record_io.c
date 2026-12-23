#include "../../src/runtime/os/components/09-directory-record-io.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

#define BS 512u
#define NB 11u
typedef struct { uint8_t bytes[BS * NB]; } disk_t;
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
    nus_fs_inode_slot slots[2];
    nus_fs_inode_table inodes;
    nus_fs_metadata root = {1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
    nus_fs_metadata file = {2u,128u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
    nus_fs_directory_entry entries[8], loaded_entries[8];
    nus_fs_directory_table dirs, loaded;
    uint8_t buffer[BS * NB];
    uint64_t blocks = 0u;
    assert(nus_fs_inode_table_init(&inodes, slots, 2u) == NUS_FS_INODE_OK);
    assert(nus_fs_inode_table_insert(&inodes, &root) == NUS_FS_INODE_OK);
    assert(nus_fs_inode_table_insert(&inodes, &file) == NUS_FS_INODE_OK);
    assert(nus_fs_directory_table_init(&dirs, entries, 8u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&dirs, 1u, 2u, "dokumen", 7u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_table_init(&loaded, loaded_entries, 8u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_records_store(&dev, 0u, &dirs, buffer,
        sizeof buffer, &blocks) == NUS_FS_DIR_IO_OK);
    assert(blocks == NB);
    assert(nus_fs_directory_records_load(&dev, 0u, NB, &inodes, &loaded,
        buffer, sizeof buffer, &blocks) == NUS_FS_DIR_IO_OK);
    assert(blocks == NB && loaded.count == 1u);
    assert(nus_fs_directory_find(&loaded, 1u, "dokumen", 7u) != 0);
    assert(nus_fs_directory_records_load(&dev, NB, 1u, &inodes, &loaded,
        buffer, sizeof buffer, &blocks) == NUS_FS_DIR_IO_RANGE);
    return 0;
}
