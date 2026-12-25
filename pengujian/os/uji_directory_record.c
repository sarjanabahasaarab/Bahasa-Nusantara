#include "../../src/runtime/os/components/09-directory-record.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    nus_fs_inode_slot slots[3];
    nus_fs_inode_table inodes;
    assert(nus_fs_inode_table_init(&inodes, slots, 3u) == NUS_FS_INODE_OK);
    nus_fs_metadata root = {1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
    nus_fs_metadata file = {2u,5u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
    assert(nus_fs_inode_table_insert(&inodes, &root) == NUS_FS_INODE_OK);
    assert(nus_fs_inode_table_insert(&inodes, &file) == NUS_FS_INODE_OK);
    uint8_t disk[2u * NUS_FS_DIRECTORY_RECORD_BYTES];
    memset(disk, 0, sizeof(disk));
    assert(nus_fs_directory_record_encode(1u,2u,"catatan.txt",11u,disk,sizeof(disk)) == NUS_FS_DIR_RECORD_OK);
    nus_fs_directory_entry entries[4];
    nus_fs_directory_table dirs;
    assert(nus_fs_directory_table_init(&dirs, entries, 4u) == NUS_FS_DIR_OK);
    assert(nus_fs_directory_record_load(disk,sizeof(disk),&inodes,&dirs) == NUS_FS_DIR_RECORD_OK);
    assert(dirs.count == 1u);
    assert(nus_fs_directory_find(&dirs,1u,"catatan.txt",11u) != 0);
    assert(nus_fs_directory_record_load(disk,sizeof(disk)-1u,&inodes,&dirs) == NUS_FS_DIR_RECORD_INVALID);
    disk[18] = 1u;
    assert(nus_fs_directory_record_load(disk,sizeof(disk),&inodes,&dirs) == NUS_FS_DIR_RECORD_CORRUPT);
    assert(dirs.count == 0u);
    disk[18] = 0u;
    assert(nus_fs_directory_record_encode(1u,99u,"hilang",6u,disk,sizeof(disk)) == NUS_FS_DIR_RECORD_OK);
    assert(nus_fs_directory_record_load(disk,sizeof(disk),&inodes,&dirs) == NUS_FS_DIR_RECORD_INODE_MISSING);
    puts("uji directory record: OK");
    return 0;
}
