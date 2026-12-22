#include "09-file-store.h"
#include <string.h>

static int store_valid(const nus_fs_file_store *store) {
    return store != 0 && store->slots != 0 && store->capacity != 0u &&
           store->count <= store->capacity;
}

const nus_fs_file_slot *nus_fs_file_find(const nus_fs_file_store *store,
                                          uint64_t inode_number) {
    if (!store_valid(store) || inode_number == 0u) return 0;
    for (size_t i = 0u; i < store->capacity; ++i) {
        const nus_fs_file_slot *slot = &store->slots[i];
        if (slot->occupied && slot->inode_number == inode_number) return slot;
    }
    return 0;
}

nus_fs_file_result nus_fs_file_store_init(nus_fs_file_store *store,
                                           nus_fs_file_slot *slots,
                                           size_t capacity) {
    if (store == 0 || slots == 0 || capacity == 0u)
        return NUS_FS_FILE_INVALID;
    store->slots = slots;
    store->capacity = capacity;
    store->count = 0u;
    for (size_t i = 0u; i < capacity; ++i)
        slots[i] = (nus_fs_file_slot){0};
    return NUS_FS_FILE_OK;
}

nus_fs_file_result nus_fs_file_register(nus_fs_file_store *store,
                                         uint64_t inode_number,
                                         uint8_t *buffer,
                                         size_t buffer_capacity) {
    if (!store_valid(store) || inode_number == 0u || buffer == 0 ||
        buffer_capacity == 0u) return NUS_FS_FILE_INVALID;
    if (nus_fs_file_find(store, inode_number) != 0)
        return NUS_FS_FILE_DUPLICATE;
    if (store->count == store->capacity) return NUS_FS_FILE_FULL;
    for (size_t i = 0u; i < store->capacity; ++i) {
        nus_fs_file_slot *slot = &store->slots[i];
        if (!slot->occupied) {
            memset(buffer, 0, buffer_capacity);
            slot->inode_number = inode_number;
            slot->data = buffer;
            slot->capacity = buffer_capacity;
            slot->size = 0u;
            slot->occupied = 1;
            ++store->count;
            return NUS_FS_FILE_OK;
        }
    }
    return NUS_FS_FILE_INVALID;
}

nus_fs_file_result nus_fs_file_unregister(nus_fs_file_store *store,
                                           uint64_t inode_number) {
    if (!store_valid(store) || inode_number == 0u)
        return NUS_FS_FILE_INVALID;
    for (size_t i = 0u; i < store->capacity; ++i) {
        nus_fs_file_slot *slot = &store->slots[i];
        if (slot->occupied && slot->inode_number == inode_number) {
            memset(slot->data, 0, slot->capacity);
            *slot = (nus_fs_file_slot){0};
            --store->count;
            return NUS_FS_FILE_OK;
        }
    }
    return NUS_FS_FILE_NOT_FOUND;
}

nus_fs_file_result nus_fs_file_write(nus_fs_file_store *store,
                                      uint64_t inode_number,
                                      size_t offset,
                                      const void *source,
                                      size_t length) {
    nus_fs_file_slot *slot = 0;
    if (!store_valid(store) || inode_number == 0u ||
        (length != 0u && source == 0)) return NUS_FS_FILE_INVALID;
    for (size_t i = 0u; i < store->capacity; ++i) {
        if (store->slots[i].occupied &&
            store->slots[i].inode_number == inode_number) {
            slot = &store->slots[i];
            break;
        }
    }
    if (slot == 0) return NUS_FS_FILE_NOT_FOUND;
    if (offset > slot->capacity || length > slot->capacity - offset)
        return NUS_FS_FILE_NO_SPACE;
    if (length == 0u) return NUS_FS_FILE_OK;
    if (offset > slot->size)
        memset(slot->data + slot->size, 0, offset - slot->size);
    memcpy(slot->data + offset, source, length);
    if (offset + length > slot->size) slot->size = offset + length;
    return NUS_FS_FILE_OK;
}

nus_fs_file_result nus_fs_file_read(const nus_fs_file_store *store,
                                     uint64_t inode_number,
                                     size_t offset,
                                     void *destination,
                                     size_t requested,
                                     size_t *bytes_read) {
    const nus_fs_file_slot *slot;
    size_t available, amount;
    if (bytes_read == 0) return NUS_FS_FILE_INVALID;
    if (!store_valid(store) || inode_number == 0u ||
        (requested != 0u && destination == 0)) return NUS_FS_FILE_INVALID;
    slot = nus_fs_file_find(store, inode_number);
    if (slot == 0) return NUS_FS_FILE_NOT_FOUND;
    if (offset > slot->size) return NUS_FS_FILE_RANGE;
    available = slot->size - offset;
    amount = requested < available ? requested : available;
    if (amount != 0u) memcpy(destination, slot->data + offset, amount);
    *bytes_read = amount;
    return NUS_FS_FILE_OK;
}

nus_fs_file_result nus_fs_file_truncate(nus_fs_file_store *store,
                                         uint64_t inode_number,
                                         size_t new_size) {
    nus_fs_file_slot *slot = 0;
    if (!store_valid(store) || inode_number == 0u)
        return NUS_FS_FILE_INVALID;
    for (size_t i = 0u; i < store->capacity; ++i) {
        if (store->slots[i].occupied &&
            store->slots[i].inode_number == inode_number) {
            slot = &store->slots[i];
            break;
        }
    }
    if (slot == 0) return NUS_FS_FILE_NOT_FOUND;
    if (new_size > slot->capacity) return NUS_FS_FILE_NO_SPACE;
    if (new_size > slot->size)
        memset(slot->data + slot->size, 0, new_size - slot->size);
    else if (new_size < slot->size)
        memset(slot->data + new_size, 0, slot->size - new_size);
    slot->size = new_size;
    return NUS_FS_FILE_OK;
}
