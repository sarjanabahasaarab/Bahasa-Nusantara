#ifndef NUSANTARA_COMPONENT_09_DIRECTORY_TABLE_H
#define NUSANTARA_COMPONENT_09_DIRECTORY_TABLE_H

#include <stddef.h>
#include <stdint.h>

#define NUS_FS_NAME_MAX 63u

typedef struct {
    uint64_t parent_inode;
    uint64_t child_inode;
    char name[NUS_FS_NAME_MAX + 1u];
    size_t name_length;
    int occupied;
} nus_fs_directory_entry;

typedef struct {
    nus_fs_directory_entry *entries;
    size_t capacity;
    size_t count;
} nus_fs_directory_table;

typedef enum {
    NUS_FS_DIR_OK = 0,
    NUS_FS_DIR_INVALID = 1,
    NUS_FS_DIR_FULL = 2,
    NUS_FS_DIR_DUPLICATE = 3,
    NUS_FS_DIR_NOT_FOUND = 4
} nus_fs_directory_result;

/* Fixed-capacity in-memory directory index; caller owns the entry array. */
nus_fs_directory_result nus_fs_directory_table_init(nus_fs_directory_table *table,
                                                      nus_fs_directory_entry *entries,
                                                      size_t capacity);
nus_fs_directory_result nus_fs_directory_insert(nus_fs_directory_table *table,
                                                 uint64_t parent_inode,
                                                 uint64_t child_inode,
                                                 const char *name,
                                                 size_t name_length);
const nus_fs_directory_entry *nus_fs_directory_find(const nus_fs_directory_table *table,
                                                      uint64_t parent_inode,
                                                      const char *name,
                                                      size_t name_length);
nus_fs_directory_result nus_fs_directory_remove(nus_fs_directory_table *table,
                                                 uint64_t parent_inode,
                                                 const char *name,
                                                 size_t name_length);
/* Rename an entry in the same directory without changing its child inode. */
nus_fs_directory_result nus_fs_directory_rename(nus_fs_directory_table *table,
                                                  uint64_t parent_inode,
                                                  const char *old_name,
                                                  size_t old_length,
                                                  const char *new_name,
                                                  size_t new_length);

#endif
