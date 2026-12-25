#include "../../src/runtime/os/components/09-path-resolve.h"
#include "../../src/runtime/os/components/09-filesystem-path.h"
#include <assert.h>
#include <stdint.h>

static void test_path_slice_contracts(void) {
    size_t offset = 777u, length = 888u;
    const char control_path[] = {'/', 'a', 1, 'b'};
    const char embedded_nul[] = {'/', 'a', '\0', 'b'};

    assert(nus_fs_path_validate("/", 1u, 1u) == NUS_PATH_OK);
    assert(nus_fs_path_validate("/a", 2u, 2u) == NUS_PATH_OK);
    assert(nus_fs_path_validate("/a", 2u, 1u) == NUS_PATH_TOO_LONG);
    assert(nus_fs_path_validate("a", 1u, 8u) == NUS_PATH_INVALID);
    assert(nus_fs_path_validate("/a/../b", 7u, 8u) == NUS_PATH_TRAVERSAL);
    assert(nus_fs_path_validate("/a/./b", 6u, 8u) == NUS_PATH_OK);
    assert(nus_fs_path_validate("/a//b", 5u, 8u) == NUS_PATH_INVALID);
    assert(nus_fs_path_validate(control_path, sizeof control_path, 8u) == NUS_PATH_INVALID);
    assert(nus_fs_path_validate(embedded_nul, sizeof embedded_nul, 8u) == NUS_PATH_INVALID);

    assert(nus_fs_path_component_at("/", 1u, 8u, 0u, &offset, &length) == 0);
    assert(offset == 777u && length == 888u);
    assert(nus_fs_path_component_at("/alpha/beta/", 12u, 16u, 0u, &offset, &length) == 1);
    assert(offset == 1u && length == 5u);
    assert(nus_fs_path_component_at("/alpha/beta/", 12u, 16u, 1u, &offset, &length) == 1);
    assert(offset == 7u && length == 4u);
    assert(nus_fs_path_component_at("/alpha/beta/", 12u, 16u, 2u, &offset, &length) == 0);
    assert(offset == 7u && length == 4u);
    assert(nus_fs_path_component_at("/a//b", 5u, 8u, 0u, &offset, &length) == -1);
    assert(offset == 7u && length == 4u);

    assert(nus_fs_path_parent("/", 1u, 8u, &offset, &length) == 0);
    assert(offset == 7u && length == 4u);
    assert(nus_fs_path_parent("/alpha", 6u, 8u, &offset, &length) == 1);
    assert(offset == 0u && length == 1u);
    assert(nus_fs_path_parent("/alpha/beta", 11u, 16u, &offset, &length) == 1);
    assert(offset == 0u && length == 6u);
    assert(nus_fs_path_parent("/alpha/beta/", 12u, 16u, &offset, &length) == 1);
    assert(offset == 0u && length == 6u);
    assert(nus_fs_path_parent("/a//b", 5u, 8u, &offset, &length) == -1);
    assert(offset == 0u && length == 6u);
}

int main(void) {
    test_path_slice_contracts();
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
