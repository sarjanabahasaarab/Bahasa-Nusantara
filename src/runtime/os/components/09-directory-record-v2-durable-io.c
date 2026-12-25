#include "09-directory-record-v2-durable-io.h"
#include <string.h>

static int ranges_overlap(const void *left, size_t left_bytes,
                            const void *right, size_t right_bytes) {
    uintptr_t a = (uintptr_t)left, b = (uintptr_t)right;
    if (left_bytes > UINTPTR_MAX - a || right_bytes > UINTPTR_MAX - b)
        return 1;
    return a < b + right_bytes && b < a + left_bytes;
}
static void put16(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}
static void put64(uint8_t *p, uint64_t value) {
    for (unsigned i = 0u; i < 8u; ++i)
        p[i] = (uint8_t)(value >> (i * 8u));
}
static const nus_fs_inode_v2_slot *find_inode(
    const nus_fs_inode_v2_table *table, uint64_t inode_number) {
    for (size_t i = 0u; i < table->capacity; ++i) {
        const nus_fs_inode_v2_slot *slot = &table->slots[i];
        if (slot->occupied &&
            slot->inode.metadata.inode_number == inode_number)
            return slot;
    }
    return 0;
}
static int valid_name(const nus_fs_directory_entry *entry) {
    if (entry->name_length == 0u ||
        entry->name_length > NUS_FS_NAME_MAX ||
        entry->name[entry->name_length] != '\0')
        return 0;
    if ((entry->name_length == 1u && entry->name[0] == '.') ||
        (entry->name_length == 2u && entry->name[0] == '.' &&
         entry->name[1] == '.'))
        return 0;
    for (size_t i = 0u; i < entry->name_length; ++i) {
        unsigned char c = (unsigned char)entry->name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return 0;
    }
    for (size_t i = entry->name_length + 1u;
         i < sizeof entry->name; ++i)
        if (entry->name[i] != '\0') return 0;
    return 1;
}
static nus_fs_directory_v2_durable_result validate_tables(
    const nus_fs_inode_v2_table *inodes,
    const nus_fs_directory_table *directories, uint64_t root_inode) {
    uint8_t encoded[NUS_FS_INODE_V2_RECORD_BYTES];
    size_t inode_count = 0u, directory_count = 0u;
    const nus_fs_inode_v2_slot *root;
    if (inodes == 0 || inodes->slots == 0 || inodes->capacity == 0u ||
        inodes->count > inodes->capacity || directories == 0 ||
        directories->entries == 0 || directories->capacity == 0u ||
        directories->count > directories->capacity)
        return NUS_FS_DIR_V2_DURABLE_INVALID;
    for (size_t i = 0u; i < inodes->capacity; ++i) {
        const nus_fs_inode_v2_slot *slot = &inodes->slots[i];
        if (slot->occupied != 0 && slot->occupied != 1)
            return NUS_FS_DIR_V2_DURABLE_INODE;
        if (!slot->occupied) continue;
        if (nus_fs_inode_v2_encode(&slot->inode, encoded, sizeof encoded) !=
            NUS_FS_INODE_V2_OK)
            return NUS_FS_DIR_V2_DURABLE_INODE;
        for (size_t j = 0u; j < i; ++j) {
            const nus_fs_inode_v2_slot *prior = &inodes->slots[j];
            if (prior->occupied &&
                prior->inode.metadata.inode_number ==
                    slot->inode.metadata.inode_number)
                return NUS_FS_DIR_V2_DURABLE_INODE;
        }
        ++inode_count;
    }
    if (inode_count != inodes->count)
        return NUS_FS_DIR_V2_DURABLE_INODE;
    root = find_inode(inodes, root_inode);
    if (root == 0 || root->inode.metadata.type != NUS_FS_NODE_DIRECTORY)
        return NUS_FS_DIR_V2_DURABLE_INODE;

    for (size_t i = 0u; i < directories->capacity; ++i) {
        const nus_fs_directory_entry *entry = &directories->entries[i];
        const nus_fs_inode_v2_slot *parent, *child;
        if (entry->occupied != 0 && entry->occupied != 1)
            return NUS_FS_DIR_V2_DURABLE_TABLE;
        if (!entry->occupied) continue;
        if (entry->parent_inode == 0u || entry->child_inode == 0u ||
            entry->parent_inode == entry->child_inode || !valid_name(entry))
            return NUS_FS_DIR_V2_DURABLE_NAME;
        parent = find_inode(inodes, entry->parent_inode);
        child = find_inode(inodes, entry->child_inode);
        if (parent == 0 || child == 0)
            return NUS_FS_DIR_V2_DURABLE_INODE;
        if (parent->inode.metadata.type != NUS_FS_NODE_DIRECTORY)
            return NUS_FS_DIR_V2_DURABLE_INODE;
        for (size_t j = 0u; j < i; ++j) {
            const nus_fs_directory_entry *prior = &directories->entries[j];
            if (prior->occupied &&
                prior->parent_inode == entry->parent_inode &&
                prior->name_length == entry->name_length &&
                memcmp(prior->name, entry->name, entry->name_length) == 0)
                return NUS_FS_DIR_V2_DURABLE_TABLE;
        }
        ++directory_count;
    }
    return directory_count == directories->count
        ? NUS_FS_DIR_V2_DURABLE_OK : NUS_FS_DIR_V2_DURABLE_TABLE;
}

nus_fs_directory_v2_durable_result nus_fs_directory_records_v2_commit_durable(
    const nus_fs_journal_durable_device *durable,
    const nus_fs_v3_format_layout *layout,
    const nus_fs_inode_v2_table *inodes,
    const nus_fs_directory_table *directories,
    uint8_t *payload_scratch, size_t payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t sequence) {
    const nus_block_device *device;
    nus_fs_journal_target target;
    nus_fs_directory_v2_durable_result tables;
    uint64_t bytes64, records = 0u;
    size_t bytes;
    if (durable == 0 || durable->device == 0 || durable->flush == 0 ||
        layout == 0 || payload_scratch == 0 ||
        journal_header_scratch == 0 || sequence == 0u)
        return NUS_FS_DIR_V2_DURABLE_INVALID;
    device = durable->device;
    if (nus_fs_v3_format_layout_validate(layout) != NUS_FS_V3_PLAN_OK ||
        device->block_size != layout->block_size ||
        device->total_blocks != layout->total_blocks ||
        device->write_blocks == 0 || device->read_blocks == 0)
        return NUS_FS_DIR_V2_DURABLE_LAYOUT;
    if (layout->directory_blocks > UINT64_MAX / layout->block_size ||
        layout->directory_blocks > layout->journal_blocks - 1u ||
        journal_header_capacity < device->block_size)
        return NUS_FS_DIR_V2_DURABLE_CAPACITY;
    bytes64 = layout->directory_blocks * (uint64_t)layout->block_size;
    if (bytes64 > SIZE_MAX || bytes64 > payload_capacity ||
        bytes64 % NUS_FS_DIRECTORY_RECORD_BYTES != 0u)
        return NUS_FS_DIR_V2_DURABLE_CAPACITY;
    tables = validate_tables(inodes, directories, layout->root_inode);
    if (tables != NUS_FS_DIR_V2_DURABLE_OK) return tables;
    if (directories->count > bytes64 / NUS_FS_DIRECTORY_RECORD_BYTES ||
        inodes->capacity > SIZE_MAX / sizeof(*inodes->slots) ||
        directories->capacity > SIZE_MAX / sizeof(*directories->entries))
        return NUS_FS_DIR_V2_DURABLE_CAPACITY;
    if (ranges_overlap(payload_scratch, payload_capacity,
                       journal_header_scratch, journal_header_capacity) ||
        ranges_overlap(payload_scratch, payload_capacity,
                       inodes->slots,
                       inodes->capacity * sizeof(*inodes->slots)) ||
        ranges_overlap(payload_scratch, payload_capacity,
                       directories->entries,
                       directories->capacity * sizeof(*directories->entries)) ||
        ranges_overlap(journal_header_scratch, journal_header_capacity,
                       inodes->slots,
                       inodes->capacity * sizeof(*inodes->slots)) ||
        ranges_overlap(journal_header_scratch, journal_header_capacity,
                       directories->entries,
                       directories->capacity * sizeof(*directories->entries)))
        return NUS_FS_DIR_V2_DURABLE_INVALID;

    bytes = (size_t)bytes64;
    memset(payload_scratch, 0, bytes);
    for (size_t i = 0u; i < directories->capacity; ++i) {
        const nus_fs_directory_entry *entry = &directories->entries[i];
        uint8_t *record;
        if (!entry->occupied) continue;
        record = payload_scratch +
            records * NUS_FS_DIRECTORY_RECORD_BYTES;
        put64(record, entry->parent_inode);
        put64(record + 8u, entry->child_inode);
        put16(record + 16u, (uint16_t)entry->name_length);
        memcpy(record + 24u, entry->name, entry->name_length);
        ++records;
    }
    target.target_lba = layout->directory_start;
    target.block_count = layout->directory_blocks;
    target.payload_offset_blocks = 0u;
    if (nus_fs_journal_batch_commit_durable(durable,
            layout->journal_start, layout->journal_blocks,
            &target, 1u, payload_scratch, bytes, sequence,
            journal_header_scratch, journal_header_capacity) !=
        NUS_FS_JOURNAL_OK)
        return NUS_FS_DIR_V2_DURABLE_JOURNAL;
    return NUS_FS_DIR_V2_DURABLE_OK;
}
