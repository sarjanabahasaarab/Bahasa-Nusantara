#ifndef NUSANTARA_COMPONENT_09_INODE_TABLE_H
#define NUSANTARA_COMPONENT_09_INODE_TABLE_H

#include <stddef.h>
#include "09-file-metadata.h"

typedef struct {
    nus_fs_metadata metadata;
    int occupied;
} nus_fs_inode_slot;

typedef struct {
    nus_fs_inode_slot *slots;
    size_t capacity;
    size_t count;
} nus_fs_inode_table;

typedef enum {
    NUS_FS_INODE_OK = 0,
    NUS_FS_INODE_INVALID = 1,
    NUS_FS_INODE_FULL = 2,
    NUS_FS_INODE_DUPLICATE = 3,
    NUS_FS_INODE_NOT_FOUND = 4
} nus_fs_inode_result;

/*
 * Initialize caller-owned storage. No allocation or persistence is performed.
 * The slots array must contain at least capacity elements.
 */
nus_fs_inode_result nus_fs_inode_table_init(nus_fs_inode_table *table,
                                             nus_fs_inode_slot *slots,
                                             size_t capacity);
nus_fs_inode_result nus_fs_inode_table_insert(nus_fs_inode_table *table,
                                               const nus_fs_metadata *metadata);
const nus_fs_metadata *nus_fs_inode_table_find(const nus_fs_inode_table *table,
                                                uint64_t inode_number);
nus_fs_inode_result nus_fs_inode_table_remove(nus_fs_inode_table *table,
                                               uint64_t inode_number);

#endif
