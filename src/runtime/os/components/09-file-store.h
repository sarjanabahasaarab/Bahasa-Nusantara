#ifndef NUSANTARA_COMPONENT_09_FILE_STORE_H
#define NUSANTARA_COMPONENT_09_FILE_STORE_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t inode_number;
    uint8_t *data;
    size_t capacity;
    size_t size;
    int occupied;
} nus_fs_file_slot;

typedef struct {
    nus_fs_file_slot *slots;
    size_t capacity;
    size_t count;
} nus_fs_file_store;

typedef enum {
    NUS_FS_FILE_OK = 0,
    NUS_FS_FILE_INVALID = 1,
    NUS_FS_FILE_FULL = 2,
    NUS_FS_FILE_DUPLICATE = 3,
    NUS_FS_FILE_NOT_FOUND = 4,
    NUS_FS_FILE_NO_SPACE = 5,
    NUS_FS_FILE_RANGE = 6
} nus_fs_file_result;

/* RAM-only store. The caller owns the slot array and every data buffer. */
nus_fs_file_result nus_fs_file_store_init(nus_fs_file_store *store,
                                           nus_fs_file_slot *slots,
                                           size_t capacity);
nus_fs_file_result nus_fs_file_register(nus_fs_file_store *store,
                                         uint64_t inode_number,
                                         uint8_t *buffer,
                                         size_t buffer_capacity);
nus_fs_file_result nus_fs_file_unregister(nus_fs_file_store *store,
                                           uint64_t inode_number);
nus_fs_file_result nus_fs_file_write(nus_fs_file_store *store,
                                      uint64_t inode_number,
                                      size_t offset,
                                      const void *source,
                                      size_t length);
nus_fs_file_result nus_fs_file_read(const nus_fs_file_store *store,
                                     uint64_t inode_number,
                                     size_t offset,
                                     void *destination,
                                     size_t requested,
                                     size_t *bytes_read);
nus_fs_file_result nus_fs_file_truncate(nus_fs_file_store *store,
                                         uint64_t inode_number,
                                         size_t new_size);
const nus_fs_file_slot *nus_fs_file_find(const nus_fs_file_store *store,
                                          uint64_t inode_number);

#endif
