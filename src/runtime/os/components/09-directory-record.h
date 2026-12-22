#ifndef NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_H
#define NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_H

#include <stddef.h>
#include <stdint.h>
#include "09-directory-table.h"
#include "09-inode-table.h"

#define NUS_FS_DIRECTORY_RECORD_BYTES 88u

typedef enum {
    NUS_FS_DIR_RECORD_OK = 0,
    NUS_FS_DIR_RECORD_INVALID = 1,
    NUS_FS_DIR_RECORD_CORRUPT = 2,
    NUS_FS_DIR_RECORD_DUPLICATE = 3,
    NUS_FS_DIR_RECORD_INODE_MISSING = 4,
    NUS_FS_DIR_RECORD_PARENT_NOT_DIRECTORY = 5,
    NUS_FS_DIR_RECORD_TABLE_FULL = 6
} nus_fs_directory_record_result;

/* Record v1: parent(8), child(8), name length(2), flags(2),
 * reserved(4), name(64), all integers little-endian. All-zero means unused. */
nus_fs_directory_record_result nus_fs_directory_record_encode(
    uint64_t parent_inode, uint64_t child_inode,
    const char *name, size_t name_length,
    uint8_t *bytes, size_t capacity);
nus_fs_directory_record_result nus_fs_directory_record_load(
    const uint8_t *bytes, size_t length,
    const nus_fs_inode_table *inodes,
    nus_fs_directory_table *directories);

#endif
