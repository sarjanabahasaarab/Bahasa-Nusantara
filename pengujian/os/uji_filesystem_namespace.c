#include "../../src/runtime/os/components/09-filesystem-namespace.h"
#include <assert.h>
#include <stdint.h>

int main(void) {
    nus_fs_inode_slot slots[8];
    nus_fs_inode_table inodes;
    nus_fs_directory_entry entries[8];
    nus_fs_directory_table dirs;
    nus_fs_metadata root = {1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
    nus_fs_metadata folder = {2u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
    nus_fs_metadata file = {3u,10u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
    nus_fs_metadata immutable = {4u,0u,0u,0u,0u,0u,0444u,1u,NUS_FS_META_IMMUTABLE,NUS_FS_NODE_REGULAR};
    nus_fs_metadata conflict = {5u,1u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
    const nus_fs_directory_entry *entry;

    assert(nus_fs_inode_table_init(&inodes, slots, 8u) == NUS_FS_INODE_OK);
    assert(nus_fs_directory_table_init(&dirs, entries, 8u) == NUS_FS_DIR_OK);
    assert(nus_fs_inode_table_insert(&inodes, &root) == NUS_FS_INODE_OK);

    assert(nus_fs_namespace_create(&inodes,&dirs,1u,&folder,"dokumen",7u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_namespace_create(&inodes,&dirs,2u,&file,"catatan.txt",11u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_namespace_create(&inodes,&dirs,1u,&file,"salinan",7u) == NUS_FS_NAMESPACE_EXISTS);
    assert(nus_fs_namespace_create(&inodes,&dirs,3u,&immutable,"terkunci",8u) == NUS_FS_NAMESPACE_NOT_DIRECTORY);
    assert(nus_fs_namespace_unlink(&inodes,&dirs,1u,"dokumen",7u) == NUS_FS_NAMESPACE_NOT_EMPTY);

    assert(nus_fs_namespace_rename(&inodes,&dirs,2u,"catatan.txt",11u,"ringkasan.txt",13u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_inode_table_find(&inodes,3u) != 0);
    assert(nus_fs_directory_find(&dirs,2u,"catatan.txt",11u) == 0);
    entry = nus_fs_directory_find(&dirs,2u,"ringkasan.txt",13u);
    assert(entry != 0 && entry->child_inode == 3u);
    assert(nus_fs_namespace_rename(&inodes,&dirs,2u,"ringkasan.txt",13u,"ringkasan.txt",13u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_namespace_rename(&inodes,&dirs,2u,"ringkasan.txt",13u,".",1u) == NUS_FS_NAMESPACE_INVALID);

    /* Collision must be checked within the same parent directory. */
    assert(nus_fs_namespace_create(&inodes,&dirs,1u,&conflict,"ringkasan.txt",13u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_namespace_rename(&inodes,&dirs,1u,"dokumen",7u,"ringkasan.txt",13u) == NUS_FS_NAMESPACE_EXISTS);

    assert(nus_fs_namespace_create(&inodes,&dirs,1u,&immutable,"terkunci",8u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_namespace_rename(&inodes,&dirs,1u,"terkunci",8u,"rahasia",7u) == NUS_FS_NAMESPACE_PROTECTED);
    assert(nus_fs_namespace_unlink(&inodes,&dirs,1u,"terkunci",8u) == NUS_FS_NAMESPACE_PROTECTED);
    assert(nus_fs_namespace_unlink(&inodes,&dirs,2u,"ringkasan.txt",13u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_inode_table_find(&inodes,3u) == 0);
    assert(nus_fs_namespace_unlink(&inodes,&dirs,1u,"ringkasan.txt",13u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_inode_table_find(&inodes,5u) == 0);
    assert(nus_fs_namespace_unlink(&inodes,&dirs,1u,"dokumen",7u) == NUS_FS_NAMESPACE_OK);
    assert(nus_fs_inode_table_find(&inodes,2u) == 0);
    assert(inodes.count == 2u);
    assert(dirs.count == 1u);
    return 0;
}
