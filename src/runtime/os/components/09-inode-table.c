#include "09-inode-table.h"

static int table_valid(const nus_fs_inode_table *table) {
    return table != 0 && table->slots != 0 && table->capacity != 0u &&
           table->count <= table->capacity;
}

nus_fs_inode_result nus_fs_inode_table_init(nus_fs_inode_table *table,
                                             nus_fs_inode_slot *slots,
                                             size_t capacity) {
    if (table == 0 || slots == 0 || capacity == 0u) return NUS_FS_INODE_INVALID;
    table->slots = slots;
    table->capacity = capacity;
    table->count = 0u;
    for (size_t i = 0u; i < capacity; ++i) {
        slots[i].metadata = (nus_fs_metadata){0};
        slots[i].occupied = 0;
    }
    return NUS_FS_INODE_OK;
}

const nus_fs_metadata *nus_fs_inode_table_find(const nus_fs_inode_table *table,
                                                uint64_t inode_number) {
    if (!table_valid(table) || inode_number == 0u) return 0;
    for (size_t i = 0u; i < table->capacity; ++i) {
        if (table->slots[i].occupied &&
            table->slots[i].metadata.inode_number == inode_number)
            return &table->slots[i].metadata;
    }
    return 0;
}

nus_fs_inode_result nus_fs_inode_table_insert(nus_fs_inode_table *table,
                                               const nus_fs_metadata *metadata) {
    if (!table_valid(table) || metadata == 0 ||
        !nus_fs_metadata_validate(metadata)) return NUS_FS_INODE_INVALID;
    if (nus_fs_inode_table_find(table, metadata->inode_number) != 0)
        return NUS_FS_INODE_DUPLICATE;
    if (table->count == table->capacity) return NUS_FS_INODE_FULL;

    for (size_t i = 0u; i < table->capacity; ++i) {
        if (!table->slots[i].occupied) {
            table->slots[i].metadata = *metadata;
            table->slots[i].occupied = 1;
            ++table->count;
            return NUS_FS_INODE_OK;
        }
    }
    return NUS_FS_INODE_INVALID;
}

nus_fs_inode_result nus_fs_inode_table_remove(nus_fs_inode_table *table,
                                               uint64_t inode_number) {
    if (!table_valid(table) || inode_number == 0u) return NUS_FS_INODE_INVALID;
    for (size_t i = 0u; i < table->capacity; ++i) {
        if (table->slots[i].occupied &&
            table->slots[i].metadata.inode_number == inode_number) {
            table->slots[i].metadata = (nus_fs_metadata){0};
            table->slots[i].occupied = 0;
            --table->count;
            return NUS_FS_INODE_OK;
        }
    }
    return NUS_FS_INODE_NOT_FOUND;
}
