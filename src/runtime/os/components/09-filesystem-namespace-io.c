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

static nus_fs_namespace_io_result encode_directory_candidate(
    const nus_block_device *device, const nus_fs_directory_table *directories,
    uint8_t *buffer, size_t capacity, uint64_t *blocks) {
    size_t bytes, used = 0u;
    uint64_t count;
    if (!device || !directories || !directories->entries ||
        !directories->capacity || directories->count > directories->capacity ||
        !buffer || !blocks || !device->block_size ||
        capacity < device->block_size)
        return NUS_FS_NAMESPACE_IO_INVALID;
    count = (uint64_t)(capacity / device->block_size);
    if (!count || count > device->total_blocks ||
        count > (uint64_t)(SIZE_MAX / device->block_size))
        return NUS_FS_NAMESPACE_IO_INVALID;
    bytes = (size_t)count * device->block_size;
    if (bytes % NUS_FS_DIRECTORY_RECORD_BYTES != 0u ||
        bytes / NUS_FS_DIRECTORY_RECORD_BYTES < directories->count)
        return NUS_FS_NAMESPACE_IO_STORAGE;
    memset(buffer, 0, bytes);
    for (size_t i = 0u; i < directories->capacity; ++i) {
        const nus_fs_directory_entry *entry = &directories->entries[i];
        if (entry->occupied != 0 && entry->occupied != 1)
            return NUS_FS_NAMESPACE_IO_INVALID;
        if (!entry->occupied) continue;
        if (!entry->parent_inode || !entry->child_inode ||
            !entry->name_length || entry->name_length > NUS_FS_NAME_MAX ||
            entry->name[entry->name_length] != '\0')
            return NUS_FS_NAMESPACE_IO_INVALID;
        if (nus_fs_directory_record_encode(entry->parent_inode,
            entry->child_inode, entry->name, entry->name_length,
            buffer + used * NUS_FS_DIRECTORY_RECORD_BYTES,
            bytes - used * NUS_FS_DIRECTORY_RECORD_BYTES) != NUS_FS_DIR_RECORD_OK)
            return NUS_FS_NAMESPACE_IO_INVALID;
        ++used;
    }
    if (used != directories->count) return NUS_FS_NAMESPACE_IO_INVALID;
    *blocks = count;
    return NUS_FS_NAMESPACE_IO_OK;
}

nus_fs_namespace_io_result nus_fs_namespace_rename_journaled(
    const nus_block_device *device, uint64_t metadata_lba,
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_entries, size_t candidate_capacity,
    uint8_t *payload_buffer, size_t payload_capacity,
    uint8_t *journal_scratch, size_t journal_scratch_capacity,
    uint64_t journal_lba, uint64_t journal_blocks, uint64_t sequence,
    uint64_t parent_inode, const char *old_name, size_t old_length,
    const char *new_name, size_t new_length) {
    nus_fs_directory_table candidate;
    nus_fs_namespace_result renamed;
    nus_fs_namespace_io_result encoded;
    uint64_t payload_blocks = 0u;
    nus_fs_journal_result committed;
    if (!device || !inodes || !directories || !directories->entries ||
        !candidate_entries || candidate_capacity < directories->capacity ||
        !payload_buffer || !journal_scratch || !sequence)
        return NUS_FS_NAMESPACE_IO_INVALID;
    memcpy(candidate_entries, directories->entries,
           directories->capacity * sizeof(*candidate_entries));
    candidate = *directories;
    candidate.entries = candidate_entries;
    renamed = nus_fs_namespace_rename(inodes, &candidate, parent_inode,
        old_name, old_length, new_name, new_length);
    if (renamed != NUS_FS_NAMESPACE_OK)
        return NUS_FS_NAMESPACE_IO_NAMESPACE;
    encoded = encode_directory_candidate(device, &candidate, payload_buffer,
        payload_capacity, &payload_blocks);
    if (encoded != NUS_FS_NAMESPACE_IO_OK) return encoded;
    committed = nus_fs_journal_commit(device, journal_lba, journal_blocks,
        metadata_lba, payload_blocks, payload_buffer, payload_capacity,
        sequence, journal_scratch, journal_scratch_capacity);
    if (committed != NUS_FS_JOURNAL_OK)
        return NUS_FS_NAMESPACE_IO_STORAGE;
    memcpy(directories->entries, candidate.entries,
           directories->capacity * sizeof(*directories->entries));
    directories->count = candidate.count;
    return NUS_FS_NAMESPACE_IO_OK;
}

nus_fs_namespace_io_result nus_fs_namespace_rename_journaled_durable(
    const nus_fs_journal_durable_device *durable, uint64_t metadata_lba,
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_entries, size_t candidate_capacity,
    uint8_t *payload_buffer, size_t payload_capacity,
    uint8_t *journal_scratch, size_t journal_scratch_capacity,
    uint64_t journal_lba, uint64_t journal_blocks, uint64_t sequence,
    uint64_t parent_inode, const char *old_name, size_t old_length,
    const char *new_name, size_t new_length) {
    const nus_block_device *device;
    nus_fs_directory_table candidate;
    nus_fs_namespace_result renamed;
    nus_fs_namespace_io_result encoded;
    uint64_t payload_blocks = 0u;
    nus_fs_journal_result committed;

    if (!durable || !durable->device || !durable->flush ||
        !inodes || !directories || !directories->entries ||
        !directories->capacity || directories->count > directories->capacity ||
        !candidate_entries || candidate_capacity < directories->capacity ||
        !payload_buffer || !journal_scratch || !sequence)
        return NUS_FS_NAMESPACE_IO_INVALID;

    device = durable->device;
    memcpy(candidate_entries, directories->entries,
           directories->capacity * sizeof(*candidate_entries));
    candidate = *directories;
    candidate.entries = candidate_entries;
    renamed = nus_fs_namespace_rename(inodes, &candidate, parent_inode,
        old_name, old_length, new_name, new_length);
    if (renamed != NUS_FS_NAMESPACE_OK)
        return NUS_FS_NAMESPACE_IO_NAMESPACE;

    encoded = encode_directory_candidate(device, &candidate, payload_buffer,
        payload_capacity, &payload_blocks);
    if (encoded != NUS_FS_NAMESPACE_IO_OK) return encoded;

    committed = nus_fs_journal_commit_durable(durable, journal_lba,
        journal_blocks, metadata_lba, payload_blocks, payload_buffer,
        payload_capacity, sequence, journal_scratch,
        journal_scratch_capacity);
    if (committed != NUS_FS_JOURNAL_OK)
        return NUS_FS_NAMESPACE_IO_STORAGE;

    memcpy(directories->entries, candidate.entries,
           directories->capacity * sizeof(*directories->entries));
    directories->count = candidate.count;
    return NUS_FS_NAMESPACE_IO_OK;
}
