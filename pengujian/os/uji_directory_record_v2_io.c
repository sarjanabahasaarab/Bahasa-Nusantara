#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-directory-record-v2-io.h"
#define BS 512u
#define BLOCKS 11u
typedef struct { uint8_t bytes[BS * BLOCKS]; } disk_t;
static int read_disk(void *context, uint64_t lba, uint64_t count, void *out) {
    disk_t *disk = (disk_t *)context;
    if (lba > BLOCKS || count > BLOCKS - lba) return -1;
    memcpy(out, disk->bytes + (size_t)lba * BS, (size_t)count * BS);
    return 0;
}
static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
}
static void put64(uint8_t *p, uint64_t v) {
    for (unsigned i = 0u; i < 8u; ++i) p[i] = (uint8_t)(v >> (i * 8u));
}
int main(void) {
    disk_t disk = {{0}};
    nus_block_device device = {&disk, BLOCKS, BS, read_disk, 0};
    nus_fs_inode_v2_slot slots[2] = {0};
    nus_fs_inode_v2_table inodes = {slots, 2u, 2u};
    nus_fs_inode_v2 root = {{1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 file = {{2u,16u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},0u,0u};
    nus_fs_directory_entry live_entries[8], candidate_entries[8];
    nus_fs_directory_table live;
    uint8_t buffer[BS * BLOCKS];
    uint64_t blocks_read = 99u;
    slots[0].inode = root; slots[0].occupied = 1;
    slots[1].inode = file; slots[1].occupied = 1;
    assert(nus_fs_directory_table_init(&live, live_entries, 8u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&live, 1u, 2u, "before", 6u) == NUS_FS_DIR_OK);

    put64(disk.bytes, 1u); put64(disk.bytes + 8u, 2u);
    put16(disk.bytes + 16u, 4u); memcpy(disk.bytes + 24u, "baru", 4u);
    assert(nus_fs_directory_records_v2_load(&device, 0u, BLOCKS, &inodes,
        &live, candidate_entries, 8u, buffer, sizeof buffer, &blocks_read) ==
        NUS_FS_DIR_IO_OK);
    assert(blocks_read == BLOCKS && live.count == 1u);
    assert(nus_fs_directory_find(&live, 1u, "baru", 4u) != 0);

    disk.bytes[20] = 1u;
    blocks_read = 77u;
    assert(nus_fs_directory_records_v2_load(&device, 0u, BLOCKS, &inodes,
        &live, candidate_entries, 8u, buffer, sizeof buffer, &blocks_read) ==
        NUS_FS_DIR_IO_CORRUPT);
    assert(blocks_read == 77u && live.count == 1u);
    assert(nus_fs_directory_find(&live, 1u, "baru", 4u) != 0);

    assert(nus_fs_directory_records_v2_load(&device, BLOCKS, 1u, &inodes,
        &live, candidate_entries, 8u, buffer, sizeof buffer, &blocks_read) ==
        NUS_FS_DIR_IO_RANGE);
    return 0;
}
