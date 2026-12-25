#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-directory-record-v2.h"

static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
}
static void put64(uint8_t *p, uint64_t v) {
    for (unsigned i = 0u; i < 8u; ++i) p[i] = (uint8_t)(v >> (i * 8u));
}
static void record(uint8_t *p, uint64_t parent, uint64_t child,
                   const char *name, size_t length) {
    memset(p, 0, NUS_FS_DIRECTORY_RECORD_BYTES);
    put64(p, parent); put64(p + 8u, child); put16(p + 16u, (uint16_t)length);
    memcpy(p + 24u, name, length);
}
int main(void) {
    nus_fs_inode_v2_slot slots[3] = {0};
    nus_fs_inode_v2_table inodes = {slots, 3u, 2u};
    nus_fs_directory_entry live_entries[4], candidate_entries[4];
    nus_fs_directory_table live;
    uint8_t bytes[2u * NUS_FS_DIRECTORY_RECORD_BYTES] = {0};
    nus_fs_inode_v2 root = {{1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 file = {{2u,5u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},0u,0u};
    assert(nus_fs_inode_v2_encode(&root, (uint8_t[80]){0}, 80u) == NUS_FS_INODE_V2_OK);
    slots[0].inode = root; slots[0].occupied = 1;
    slots[1].inode = file; slots[1].occupied = 1;
    assert(nus_fs_directory_table_init(&live, live_entries, 4u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&live, 1u, 2u, "keep", 4u) == NUS_FS_DIR_OK);

    record(bytes, 1u, 2u, "catatan.txt", 11u);
    assert(nus_fs_directory_record_v2_load(bytes, sizeof bytes, &inodes,
        &live, candidate_entries, 4u) == NUS_FS_DIR_RECORD_OK);
    assert(live.count == 1u);
    assert(nus_fs_directory_find(&live, 1u, "catatan.txt", 11u) != 0);

    record(bytes, 1u, 99u, "hilang", 6u);
    assert(nus_fs_directory_record_v2_load(bytes, sizeof bytes, &inodes,
        &live, candidate_entries, 4u) == NUS_FS_DIR_RECORD_INODE_MISSING);
    assert(live.count == 1u);
    assert(nus_fs_directory_find(&live, 1u, "catatan.txt", 11u) != 0);

    record(bytes, 2u, 1u, "salah", 5u);
    assert(nus_fs_directory_record_v2_load(bytes, sizeof bytes, &inodes,
        &live, candidate_entries, 4u) == NUS_FS_DIR_RECORD_PARENT_NOT_DIRECTORY);
    assert(live.count == 1u);

    record(bytes, 1u, 2u, "duplikat", 8u);
    record(bytes + NUS_FS_DIRECTORY_RECORD_BYTES, 1u, 2u, "duplikat", 8u);
    assert(nus_fs_directory_record_v2_load(bytes, sizeof bytes, &inodes,
        &live, candidate_entries, 4u) == NUS_FS_DIR_RECORD_DUPLICATE);
    assert(live.count == 1u);

    record(bytes, 1u, 2u, "rusak", 5u);
    bytes[20] = 1u;
    assert(nus_fs_directory_record_v2_load(bytes, sizeof bytes, &inodes,
        &live, candidate_entries, 4u) == NUS_FS_DIR_RECORD_CORRUPT);
    assert(live.count == 1u);

    inodes.count = 3u;
    assert(nus_fs_directory_record_v2_load(bytes, sizeof bytes, &inodes,
        &live, candidate_entries, 4u) == NUS_FS_DIR_RECORD_INVALID);
    assert(live.count == 1u);
    return 0;
}
