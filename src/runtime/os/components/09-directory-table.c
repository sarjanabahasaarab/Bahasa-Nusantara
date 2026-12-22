#include "09-directory-table.h"
#include <string.h>

static int table_valid(const nus_fs_directory_table *table) {
    return table != 0 && table->entries != 0 && table->capacity != 0u &&
           table->count <= table->capacity;
}

static int name_valid(const char *name, size_t length) {
    if (name == 0 || length == 0u || length > NUS_FS_NAME_MAX) return 0;
    if ((length == 1u && name[0] == '.') ||
        (length == 2u && name[0] == '.' && name[1] == '.')) return 0;
    for (size_t i = 0u; i < length; ++i) {
        unsigned char ch = (unsigned char)name[i];
        int alpha = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
        int digit = ch >= '0' && ch <= '9';
        if (!alpha && !digit && ch != '.' && ch != '_' && ch != '-') return 0;
    }
    return 1;
}

nus_fs_directory_result nus_fs_directory_table_init(nus_fs_directory_table *table,
                                                      nus_fs_directory_entry *entries,
                                                      size_t capacity) {
    if (table == 0 || entries == 0 || capacity == 0u)
        return NUS_FS_DIR_INVALID;
    table->entries = entries;
    table->capacity = capacity;
    table->count = 0u;
    for (size_t i = 0u; i < capacity; ++i) {
        entries[i] = (nus_fs_directory_entry){0};
    }
    return NUS_FS_DIR_OK;
}

const nus_fs_directory_entry *nus_fs_directory_find(const nus_fs_directory_table *table,
                                                      uint64_t parent_inode,
                                                      const char *name,
                                                      size_t name_length) {
    if (!table_valid(table) || parent_inode == 0u ||
        !name_valid(name, name_length)) return 0;
    for (size_t i = 0u; i < table->capacity; ++i) {
        const nus_fs_directory_entry *entry = &table->entries[i];
        if (entry->occupied && entry->parent_inode == parent_inode &&
            entry->name_length == name_length &&
            memcmp(entry->name, name, name_length) == 0) return entry;
    }
    return 0;
}

nus_fs_directory_result nus_fs_directory_insert(nus_fs_directory_table *table,
                                                 uint64_t parent_inode,
                                                 uint64_t child_inode,
                                                 const char *name,
                                                 size_t name_length) {
    if (!table_valid(table) || parent_inode == 0u || child_inode == 0u ||
        !name_valid(name, name_length)) return NUS_FS_DIR_INVALID;
    if (nus_fs_directory_find(table, parent_inode, name, name_length) != 0)
        return NUS_FS_DIR_DUPLICATE;
    if (table->count == table->capacity) return NUS_FS_DIR_FULL;
    for (size_t i = 0u; i < table->capacity; ++i) {
        nus_fs_directory_entry *entry = &table->entries[i];
        if (!entry->occupied) {
            entry->parent_inode = parent_inode;
            entry->child_inode = child_inode;
            memcpy(entry->name, name, name_length);
            entry->name[name_length] = '\0';
            entry->name_length = name_length;
            entry->occupied = 1;
            ++table->count;
            return NUS_FS_DIR_OK;
        }
    }
    return NUS_FS_DIR_INVALID;
}

nus_fs_directory_result nus_fs_directory_remove(nus_fs_directory_table *table,
                                                 uint64_t parent_inode,
                                                 const char *name,
                                                 size_t name_length) {
    if (!table_valid(table) || parent_inode == 0u ||
        !name_valid(name, name_length)) return NUS_FS_DIR_INVALID;
    for (size_t i = 0u; i < table->capacity; ++i) {
        nus_fs_directory_entry *entry = &table->entries[i];
        if (entry->occupied && entry->parent_inode == parent_inode &&
            entry->name_length == name_length &&
            memcmp(entry->name, name, name_length) == 0) {
            *entry = (nus_fs_directory_entry){0};
            --table->count;
            return NUS_FS_DIR_OK;
        }
    }
    return NUS_FS_DIR_NOT_FOUND;
}
