#include "../../src/runtime/os/components/09-path-resolve.h"
#include <assert.h>
#include <stdint.h>

int main(void) {
    nus_fs_inode_slot inode_slots[4];
    nus_fs_inode_table inodes;
    nus_fs_directory_entry directory_entries[4];
    nus_fs_directory_table directories;
    nus_fs_metadata root = {1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
    nus_fs_metadata docs = {2u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
    nus_fs_metadata nested = {3u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
    nus_fs_metadata file = {4u,32u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
    uint64_t found = 99u;

    assert(nus_fs_inode_table_init(&inodes, inode_slots, 4u) == NUS_FS_INODE_OK);
    assert(nus_fs_inode_table_insert(&inodes, &root) == NUS_FS_INODE_OK);
    assert(nus_fs_inode_table_insert(&inodes, &docs) == NUS_FS_INODE_OK);
    assert(nus_fs_inode_table_insert(&inodes, &nested) == NUS_FS_INODE_OK);
    assert(nus_fs_inode_table_insert(&inodes, &file) == NUS_FS_INODE_OK);
    assert(nus_fs_directory_table_init(&directories, directory_entries, 4u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories, 1u, 2u, "dokumen", 7u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories, 2u, 3u, "arsip", 5u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories, 3u, 4u, "catatan.txt", 11u) == NUS_FS_DIR_OK);

    assert(nus_fs_resolve_path("/", 1u, 128u, 1u, &inodes, &directories, &found) == NUS_FS_RESOLVE_OK);
    assert(found == 1u);
    assert(nus_fs_resolve_path("/dokumen/arsip/catatan.txt", sizeof("/dokumen/arsip/catatan.txt") - 1u, 128u, 1u, &inodes, &directories, &found) == NUS_FS_RESOLVE_OK);
    assert(found == 4u);
    assert(nus_fs_resolve_path("/dokumen/arsip/", sizeof("/dokumen/arsip/") - 1u, 128u, 1u, &inodes, &directories, &found) == NUS_FS_RESOLVE_OK);
    assert(found == 3u);
    assert(nus_fs_resolve_path("/dokumen/hilang", sizeof("/dokumen/hilang") - 1u, 128u, 1u, &inodes, &directories, &found) == NUS_FS_RESOLVE_NOT_FOUND);
    assert(nus_fs_resolve_path("/dokumen/arsip/catatan.txt/anak", sizeof("/dokumen/arsip/catatan.txt/anak") - 1u, 128u, 1u, &inodes, &directories, &found) == NUS_FS_RESOLVE_NOT_DIRECTORY);
    assert(nus_fs_resolve_path("/dokumen/../catatan.txt", sizeof("/dokumen/../catatan.txt") - 1u, 128u, 1u, &inodes, &directories, &found) == NUS_FS_RESOLVE_INVALID);
    assert(nus_fs_resolve_path("/dokumen//arsip", sizeof("/dokumen//arsip") - 1u, 128u, 1u, &inodes, &directories, &found) == NUS_FS_RESOLVE_INVALID);
    assert(found == 3u);
    return 0;
}
