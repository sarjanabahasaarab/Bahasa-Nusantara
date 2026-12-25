#include "09-filesystem-namespace-io.h"
#include <string.h>

nus_fs_namespace_io_result nus_fs_namespace_rename_persist(
    const nus_block_device *device, uint64_t metadata_lba,
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_entries, size_t candidate_capacity,
    uint8_t *io_buffer, size_t io_buffer_capacity,
    uint64_t *blocks_written, uint64_t parent_inode,
    const char *old_name, size_t old_length,
    const char *new_name, size_t new_length) {
    nus_fs_directory_table candidate;
    nus_fs_namespace_result rename_result;
    nus_fs_directory_io_result store_result;

    if (device == 0 || inodes == 0 || directories == 0 ||
        directories->entries == 0 || directories->capacity == 0u ||
        directories->count > directories->capacity ||
        candidate_entries == 0 || candidate_capacity < directories->capacity ||
        io_buffer == 0 || blocks_written == 0)
        return NUS_FS_NAMESPACE_IO_INVALID;

    *blocks_written = 0u;
    memcpy(candidate_entries, directories->entries,
           directories->capacity * sizeof(*candidate_entries));
    candidate = *directories;
    candidate.entries = candidate_entries;

    rename_result = nus_fs_namespace_rename(
        inodes, &candidate, parent_inode, old_name, old_length,
        new_name, new_length);
    if (rename_result != NUS_FS_NAMESPACE_OK)
        return NUS_FS_NAMESPACE_IO_NAMESPACE;

    store_result = nus_fs_directory_records_store(
        device, metadata_lba, &candidate, io_buffer, io_buffer_capacity,
        blocks_written);
    if (store_result != NUS_FS_DIR_IO_OK) {
        *blocks_written = 0u;
        return NUS_FS_NAMESPACE_IO_STORAGE;
    }

    memcpy(directories->entries, candidate.entries,
           directories->capacity * sizeof(*directories->entries));
    directories->count = candidate.count;
    return NUS_FS_NAMESPACE_IO_OK;
}
