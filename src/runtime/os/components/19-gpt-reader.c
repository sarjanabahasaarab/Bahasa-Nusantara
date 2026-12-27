#include "19-gpt-reader.h"

#define GPT_HEADER_MIN_SIZE 92u
#define GPT_MAX_ENTRY_COUNT 4096u
#define GPT_MAX_ENTRY_SIZE 4096u

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t read_le64(const uint8_t *p) {
    return (uint64_t)read_le32(p) | ((uint64_t)read_le32(p + 4u) << 32);
}

static int bytes_nonzero(const uint8_t *p, size_t n) {
    size_t i;
    uint8_t value = 0u;
    for (i = 0u; i < n; ++i) value |= p[i];
    return value != 0u;
}

static int bytes_equal(const uint8_t *a, const uint8_t *b, size_t n) {
    size_t i;
    for (i = 0u; i < n; ++i)
        if (a[i] != b[i]) return 0;
    return 1;
}

uint32_t nus_gpt_crc32(const void *data, size_t length) {
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t crc = UINT32_C(0xFFFFFFFF);
    size_t i;
    unsigned bit;
    if (bytes == NULL && length != 0u) return 0u;
    for (i = 0u; i < length; ++i) {
        crc ^= bytes[i];
        for (bit = 0u; bit < 8u; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1u) ^ (UINT32_C(0xEDB88320) & mask);
        }
    }
    return ~crc;
}

nus_gpt_status nus_gpt_header_validate(
    const uint8_t *sector, size_t sector_size,
    uint64_t expected_header_lba, uint64_t disk_sectors,
    nus_gpt_header_info *out) {
    uint32_t header_size, expected_crc;
    uint64_t entry_bytes, entry_sectors, entries_end;
    nus_gpt_header_info parsed;

    if (sector == NULL || out == NULL) return NUS_GPT_INVALID_ARGUMENT;
    if (sector_size < GPT_HEADER_MIN_SIZE || sector_size > 4096u ||
        (sector_size & (sector_size - 1u)) != 0u)
        return NUS_GPT_BAD_HEADER_SIZE;
    if (disk_sectors < 3u || expected_header_lba >= disk_sectors)
        return NUS_GPT_BAD_GEOMETRY;
    if (sector[0] != 'E' || sector[1] != 'F' || sector[2] != 'I' ||
        sector[3] != ' ' || sector[4] != 'P' || sector[5] != 'A' ||
        sector[6] != 'R' || sector[7] != 'T')
        return NUS_GPT_BAD_SIGNATURE;
    if (read_le32(sector + 8u) != UINT32_C(0x00010000))
        return NUS_GPT_UNSUPPORTED_REVISION;

    header_size = read_le32(sector + 12u);
    if (header_size < GPT_HEADER_MIN_SIZE || header_size > sector_size)
        return NUS_GPT_BAD_HEADER_SIZE;
    if (read_le32(sector + 20u) != 0u)
        return NUS_GPT_BAD_GEOMETRY;

    expected_crc = read_le32(sector + 16u);
    {
        uint8_t crc_buffer[4096];
        size_t i;
        for (i = 0u; i < header_size; ++i) crc_buffer[i] = sector[i];
        for (i = 16u; i < 20u; ++i) crc_buffer[i] = 0u;
        if (nus_gpt_crc32(crc_buffer, header_size) != expected_crc)
            return NUS_GPT_BAD_HEADER_CRC;
    }

    parsed.current_lba = read_le64(sector + 24u);
    parsed.backup_lba = read_le64(sector + 32u);
    parsed.first_usable_lba = read_le64(sector + 40u);
    parsed.last_usable_lba = read_le64(sector + 48u);
    for (size_t i = 0u; i < sizeof parsed.disk_guid; ++i)
        parsed.disk_guid[i] = sector[56u + i];
    parsed.entries_lba = read_le64(sector + 72u);
    parsed.entry_count = read_le32(sector + 80u);
    parsed.entry_size = read_le32(sector + 84u);
    parsed.entries_crc32 = read_le32(sector + 88u);

    if (parsed.current_lba != expected_header_lba ||
        parsed.backup_lba >= disk_sectors ||
        parsed.backup_lba == parsed.current_lba ||
        parsed.first_usable_lba < 2u ||
        parsed.first_usable_lba > parsed.last_usable_lba ||
        parsed.last_usable_lba >= disk_sectors - 1u ||
        parsed.entries_lba >= disk_sectors)
        return NUS_GPT_BAD_GEOMETRY;
    if (!bytes_nonzero(parsed.disk_guid, sizeof parsed.disk_guid))
        return NUS_GPT_BAD_DISK_GUID;
    if ((expected_header_lba == 1u &&
         parsed.backup_lba != disk_sectors - 1u) ||
        (expected_header_lba == disk_sectors - 1u &&
         parsed.backup_lba != 1u) ||
        (expected_header_lba != 1u &&
         expected_header_lba != disk_sectors - 1u))
        return NUS_GPT_BAD_GEOMETRY;

    if (parsed.entry_count == 0u || parsed.entry_count > GPT_MAX_ENTRY_COUNT ||
        parsed.entry_size < 128u || parsed.entry_size > GPT_MAX_ENTRY_SIZE ||
        (parsed.entry_size & 7u) != 0u ||
        (uint64_t)parsed.entry_count > UINT64_MAX / parsed.entry_size)
        return NUS_GPT_BAD_ENTRY_LAYOUT;

    entry_bytes = (uint64_t)parsed.entry_count * parsed.entry_size;
    entry_sectors = (entry_bytes + (uint64_t)sector_size - 1u) /
                    (uint64_t)sector_size;
    if (entry_sectors == 0u || parsed.entries_lba > UINT64_MAX - entry_sectors)
        return NUS_GPT_BAD_ENTRY_LAYOUT;
    entries_end = parsed.entries_lba + entry_sectors;
    if (entries_end > disk_sectors ||
        (parsed.entries_lba <= parsed.current_lba &&
         parsed.current_lba < entries_end) ||
        (parsed.entries_lba <= parsed.backup_lba &&
         parsed.backup_lba < entries_end))
        return NUS_GPT_BAD_GEOMETRY;

    if (expected_header_lba == 1u) {
        if (parsed.entries_lba <= parsed.current_lba ||
            entries_end > parsed.first_usable_lba)
            return NUS_GPT_BAD_GEOMETRY;
    } else {
        if (parsed.entries_lba <= parsed.last_usable_lba ||
            entries_end > parsed.current_lba)
            return NUS_GPT_BAD_GEOMETRY;
    }

    *out = parsed;
    return NUS_GPT_OK;
}

nus_gpt_status nus_gpt_entries_validate(
    const uint8_t *entries, size_t entries_bytes,
    const nus_gpt_header_info *header,
    uint32_t *out_active_count) {
    uint64_t required64;
    size_t required, i, j;
    uint32_t active = 0u;

    if (entries == NULL || header == NULL || out_active_count == NULL)
        return NUS_GPT_INVALID_ARGUMENT;
    if (header->entry_count == 0u || header->entry_count > GPT_MAX_ENTRY_COUNT ||
        header->entry_size < 128u || header->entry_size > GPT_MAX_ENTRY_SIZE ||
        (header->entry_size & 7u) != 0u)
        return NUS_GPT_BAD_ENTRY_LAYOUT;
    required64 = (uint64_t)header->entry_count * (uint64_t)header->entry_size;
    if (required64 > (uint64_t)SIZE_MAX) return NUS_GPT_BAD_ENTRY_LAYOUT;
    required = (size_t)required64;
    if (entries_bytes < required) return NUS_GPT_TRUNCATED_ENTRIES;
    if (nus_gpt_crc32(entries, required) != header->entries_crc32)
        return NUS_GPT_BAD_ENTRY_CRC;

    for (i = 0u; i < header->entry_count; ++i) {
        const uint8_t *entry = entries + (i * (size_t)header->entry_size);
        uint64_t first, last;
        if (!bytes_nonzero(entry, 16u)) continue;
        if (!bytes_nonzero(entry + 16u, 16u)) return NUS_GPT_BAD_PARTITION;
        first = read_le64(entry + 32u);
        last = read_le64(entry + 40u);
        if (first < header->first_usable_lba ||
            first > last || last > header->last_usable_lba)
            return NUS_GPT_BAD_PARTITION;
        for (j = 0u; j < i; ++j) {
            const uint8_t *prior = entries + (j * (size_t)header->entry_size);
            uint64_t prior_first, prior_last;
            if (!bytes_nonzero(prior, 16u)) continue;
            prior_first = read_le64(prior + 32u);
            prior_last = read_le64(prior + 40u);
            if (first <= prior_last && prior_first <= last)
                return NUS_GPT_PARTITION_OVERLAP;
            if (bytes_nonzero(prior + 16u, 16u)) {
                size_t k;
                for (k = 0u; k < 16u; ++k)
                    if (entry[16u + k] != prior[16u + k]) break;
                if (k == 16u) return NUS_GPT_BAD_PARTITION;
            }
        }
        ++active;
    }
    *out_active_count = active;
    return NUS_GPT_OK;
}

nus_gpt_status nus_gpt_pair_validate(
    const uint8_t *primary_sector, const uint8_t *backup_sector,
    size_t sector_size, uint64_t disk_sectors,
    const uint8_t *primary_entries, const uint8_t *backup_entries,
    size_t entries_bytes, uint32_t *out_active_count) {
    nus_gpt_header_info primary, backup;
    uint32_t active = 0u;
    uint64_t required64;
    size_t required;
    nus_gpt_status status;

    if (primary_sector == NULL || backup_sector == NULL ||
        primary_entries == NULL || backup_entries == NULL ||
        out_active_count == NULL)
        return NUS_GPT_INVALID_ARGUMENT;
    status = nus_gpt_header_validate(primary_sector, sector_size, 1u,
                                     disk_sectors, &primary);
    if (status != NUS_GPT_OK) return status;
    status = nus_gpt_header_validate(backup_sector, sector_size,
                                     disk_sectors - 1u, disk_sectors, &backup);
    if (status != NUS_GPT_OK) return status;

    if (primary.backup_lba != backup.current_lba ||
        backup.backup_lba != primary.current_lba ||
        primary.first_usable_lba != backup.first_usable_lba ||
        primary.last_usable_lba != backup.last_usable_lba ||
        primary.entry_count != backup.entry_count ||
        primary.entry_size != backup.entry_size ||
        primary.entries_crc32 != backup.entries_crc32 ||
        !bytes_equal(primary.disk_guid, backup.disk_guid,
                     sizeof primary.disk_guid))
        return NUS_GPT_HEADER_MISMATCH;

    required64 = (uint64_t)primary.entry_count * primary.entry_size;
    if (required64 > (uint64_t)SIZE_MAX) return NUS_GPT_BAD_ENTRY_LAYOUT;
    required = (size_t)required64;
    if (entries_bytes < required) return NUS_GPT_TRUNCATED_ENTRIES;
    status = nus_gpt_entries_validate(primary_entries, entries_bytes,
                                      &primary, &active);
    if (status != NUS_GPT_OK) return status;
    status = nus_gpt_entries_validate(backup_entries, entries_bytes,
                                      &backup, &active);
    if (status != NUS_GPT_OK) return status;
    if (!bytes_equal(primary_entries, backup_entries, required))
        return NUS_GPT_HEADER_MISMATCH;

    *out_active_count = active;
    return NUS_GPT_OK;
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int parse_partuuid(const char *text, size_t text_length, uint8_t raw_guid[16]) {
    uint8_t canonical[16];
    size_t text_index = 0u, byte_index = 0u;
    if (text == NULL || text_length != 36u) return 0;
    while (text_index < 36u) {
        if (text_index == 8u || text_index == 13u ||
            text_index == 18u || text_index == 23u) {
            if (text[text_index] != '-') return 0;
            ++text_index;
            continue;
        }
        int high = hex_value(text[text_index]);
        int low = hex_value(text[text_index + 1u]);
        if (high < 0 || low < 0 || byte_index >= 16u) return 0;
        canonical[byte_index++] = (uint8_t)(((unsigned)high << 4u) | (unsigned)low);
        text_index += 2u;
    }
    if (byte_index != 16u) return 0;
    raw_guid[0] = canonical[3]; raw_guid[1] = canonical[2];
    raw_guid[2] = canonical[1]; raw_guid[3] = canonical[0];
    raw_guid[4] = canonical[5]; raw_guid[5] = canonical[4];
    raw_guid[6] = canonical[7]; raw_guid[7] = canonical[6];
    for (size_t i = 8u; i < 16u; ++i) raw_guid[i] = canonical[i];
    return 1;
}

nus_gpt_status nus_gpt_find_partition_by_partuuid(
    const uint8_t *primary_sector, const uint8_t *backup_sector,
    size_t sector_size, uint64_t disk_sectors,
    const uint8_t *primary_entries, const uint8_t *backup_entries,
    size_t entries_bytes, const char *partuuid, size_t partuuid_length,
    nus_gpt_partition_info *out) {
    nus_gpt_header_info primary;
    nus_gpt_partition_info candidate;
    uint8_t raw_guid[16];
    uint32_t active_count = 0u;
    nus_gpt_status status;
    if (out == NULL || !parse_partuuid(partuuid, partuuid_length, raw_guid))
        return NUS_GPT_INVALID_ARGUMENT;
    status = nus_gpt_pair_validate(primary_sector, backup_sector, sector_size,
        disk_sectors, primary_entries, backup_entries, entries_bytes, &active_count);
    if (status != NUS_GPT_OK) return status;
    status = nus_gpt_header_validate(primary_sector, sector_size, 1u,
        disk_sectors, &primary);
    if (status != NUS_GPT_OK) return status;
    (void)active_count;
    for (uint32_t i = 0u; i < primary.entry_count; ++i) {
        const uint8_t *entry = primary_entries + (size_t)i * primary.entry_size;
        if (!bytes_nonzero(entry, 16u) ||
            !bytes_equal(entry + 16u, raw_guid, sizeof raw_guid))
            continue;
        candidate.first_lba = read_le64(entry + 32u);
        candidate.last_lba = read_le64(entry + 40u);
        if (candidate.last_lba < candidate.first_lba ||
            candidate.last_lba - candidate.first_lba == UINT64_MAX)
            return NUS_GPT_BAD_PARTITION;
        candidate.block_count = candidate.last_lba - candidate.first_lba + 1u;
        for (size_t j = 0u; j < sizeof candidate.type_guid; ++j) {
            candidate.type_guid[j] = entry[j];
            candidate.unique_guid[j] = entry[16u + j];
        }
        *out = candidate;
        return NUS_GPT_OK;
    }
    return NUS_GPT_PARTITION_NOT_FOUND;
}

typedef struct {
    const void *pointer;
    size_t bytes;
} gpt_memory_range;

static int gpt_ranges_overlap(const void *a, size_t a_bytes,
                              const void *b, size_t b_bytes) {
    uintptr_t aa = (uintptr_t)a, bb = (uintptr_t)b;
    if (a_bytes > UINTPTR_MAX - aa || b_bytes > UINTPTR_MAX - bb) return 1;
    return aa < bb + b_bytes && bb < aa + a_bytes;
}

static int protective_mbr_valid(const uint8_t *mbr, uint64_t disk_sectors) {
    const uint8_t *entry;
    uint64_t expected_size;
    if (mbr[510u] != 0x55u || mbr[511u] != 0xAAu || disk_sectors < 3u)
        return 0;
    entry = mbr + 446u;
    if (entry[0] != 0u || entry[4] != 0xEEu ||
        read_le32(entry + 8u) != 1u)
        return 0;
    expected_size = disk_sectors - 1u;
    if (expected_size > UINT32_MAX) expected_size = UINT32_MAX;
    if (read_le32(entry + 12u) != (uint32_t)expected_size) return 0;
    for (size_t i = 1u; i < 4u; ++i) {
        const uint8_t *other = mbr + 446u + i * 16u;
        if (bytes_nonzero(other, 16u)) return 0;
    }
    return 1;
}

static int gpt_entry_workspace_bytes(const nus_gpt_header_info *header,
                                     uint32_t block_size,
                                     size_t *read_bytes,
                                     uint64_t *read_blocks) {
    uint64_t required, blocks, padded;
    if (header == NULL || read_bytes == NULL || read_blocks == NULL ||
        block_size == 0u) return 0;
    required = (uint64_t)header->entry_count * header->entry_size;
    if (required == 0u || required > UINT64_MAX - (uint64_t)block_size + 1u)
        return 0;
    blocks = (required + (uint64_t)block_size - 1u) / (uint64_t)block_size;
    if (blocks == 0u || blocks > UINT64_MAX / block_size) return 0;
    padded = blocks * (uint64_t)block_size;
    if (padded > (uint64_t)SIZE_MAX) return 0;
    *read_bytes = (size_t)padded;
    *read_blocks = blocks;
    return 1;
}

nus_gpt_status nus_gpt_device_find_partition_by_partuuid(
    const nus_block_device *device, const char *partuuid,
    size_t partuuid_length, nus_gpt_device_workspace *workspace,
    nus_gpt_partition_info *out) {
    nus_gpt_header_info primary, backup;
    nus_gpt_partition_info candidate;
    uint32_t active_count = 0u;
    size_t primary_read_bytes, backup_read_bytes;
    uint64_t primary_read_blocks, backup_read_blocks;
    uint32_t block_size;
    gpt_memory_range ranges[5];
    nus_gpt_status status;

    if (device == NULL || workspace == NULL || out == NULL ||
        device->read_blocks == NULL || device->total_blocks < 3u ||
        partuuid == NULL || partuuid_length != 36u ||
        gpt_ranges_overlap(out,sizeof(*out),device,sizeof(*device)))
        return NUS_GPT_INVALID_ARGUMENT;
    block_size = device->block_size;
    if (block_size < 512u || block_size > 4096u ||
        (block_size & (block_size - 1u)) != 0u)
        return NUS_GPT_BAD_HEADER_SIZE;

    ranges[0] = (gpt_memory_range){workspace->sector_scratch,workspace->sector_scratch_capacity};
    ranges[1] = (gpt_memory_range){workspace->primary_header_scratch,workspace->primary_header_capacity};
    ranges[2] = (gpt_memory_range){workspace->backup_header_scratch,workspace->backup_header_capacity};
    ranges[3] = (gpt_memory_range){workspace->primary_entries_scratch,workspace->primary_entries_capacity};
    ranges[4] = (gpt_memory_range){workspace->backup_entries_scratch,workspace->backup_entries_capacity};
    for (size_t i = 0u; i < 5u; ++i) {
        if (ranges[i].pointer == NULL) return NUS_GPT_INVALID_ARGUMENT;
        if (ranges[i].bytes == 0u) return NUS_GPT_WORKSPACE_TOO_SMALL;
        if (gpt_ranges_overlap(ranges[i].pointer,ranges[i].bytes,out,sizeof(*out)) ||
            gpt_ranges_overlap(ranges[i].pointer,ranges[i].bytes,device,sizeof(*device)))
            return NUS_GPT_INVALID_ARGUMENT;
        for (size_t j = 0u; j < i; ++j)
            if (gpt_ranges_overlap(ranges[i].pointer,ranges[i].bytes,
                                   ranges[j].pointer,ranges[j].bytes))
                return NUS_GPT_INVALID_ARGUMENT;
    }
    if (workspace->sector_scratch_capacity < block_size ||
        workspace->primary_header_capacity < block_size ||
        workspace->backup_header_capacity < block_size)
        return NUS_GPT_WORKSPACE_TOO_SMALL;

    if (nus_block_device_read(device,0u,1u,workspace->sector_scratch,
                              workspace->sector_scratch_capacity) != NUS_BLOCK_IO_OK)
        return NUS_GPT_DEVICE_IO_FAILED;
    if (!protective_mbr_valid(workspace->sector_scratch,device->total_blocks))
        return NUS_GPT_PROTECTIVE_MBR_INVALID;
    if (nus_block_device_read(device,1u,1u,workspace->primary_header_scratch,
                              workspace->primary_header_capacity) != NUS_BLOCK_IO_OK ||
        nus_block_device_read(device,device->total_blocks-1u,1u,
                              workspace->backup_header_scratch,
                              workspace->backup_header_capacity) != NUS_BLOCK_IO_OK)
        return NUS_GPT_DEVICE_IO_FAILED;
    status = nus_gpt_header_validate(workspace->primary_header_scratch,block_size,
        1u,device->total_blocks,&primary);
    if (status != NUS_GPT_OK) return status;
    status = nus_gpt_header_validate(workspace->backup_header_scratch,block_size,
        device->total_blocks-1u,device->total_blocks,&backup);
    if (status != NUS_GPT_OK) return status;
    if (!gpt_entry_workspace_bytes(&primary,block_size,&primary_read_bytes,
                                   &primary_read_blocks) ||
        !gpt_entry_workspace_bytes(&backup,block_size,&backup_read_bytes,
                                   &backup_read_blocks))
        return NUS_GPT_BAD_ENTRY_LAYOUT;
    if (workspace->primary_entries_capacity < primary_read_bytes ||
        workspace->backup_entries_capacity < backup_read_bytes)
        return NUS_GPT_WORKSPACE_TOO_SMALL;
    if (nus_block_device_read(device,primary.entries_lba,primary_read_blocks,
        workspace->primary_entries_scratch,workspace->primary_entries_capacity) != NUS_BLOCK_IO_OK ||
        nus_block_device_read(device,backup.entries_lba,backup_read_blocks,
        workspace->backup_entries_scratch,workspace->backup_entries_capacity) != NUS_BLOCK_IO_OK)
        return NUS_GPT_DEVICE_IO_FAILED;
    status = nus_gpt_pair_validate(workspace->primary_header_scratch,
        workspace->backup_header_scratch,block_size,device->total_blocks,
        workspace->primary_entries_scratch,workspace->backup_entries_scratch,
        primary_read_bytes,&active_count);
    if (status != NUS_GPT_OK) return status;
    (void)active_count;
    status = nus_gpt_find_partition_by_partuuid(
        workspace->primary_header_scratch,workspace->backup_header_scratch,
        block_size,device->total_blocks,workspace->primary_entries_scratch,
        workspace->backup_entries_scratch,primary_read_bytes,
        partuuid,partuuid_length,&candidate);
    if (status != NUS_GPT_OK) return status;
    *out = candidate;
    return NUS_GPT_OK;
}

nus_gpt_status nus_gpt_open_partition_by_partuuid(
    const nus_block_device *device, const char *partuuid,
    size_t partuuid_length, nus_gpt_device_workspace *workspace,
    nus_partition_block_device_context *partition_context,
    void *flush_context, nus_partition_flush_fn flush,
    nus_block_device *partition_device,
    nus_gpt_partition_info *partition_info) {
    nus_gpt_partition_info selected;
    nus_gpt_status status;
    if (device == NULL || workspace == NULL || partition_context == NULL ||
        partition_device == NULL || partition_info == NULL ||
        partition_context == (nus_partition_block_device_context *)device ||
        partition_device == device ||
        (device->write_blocks != NULL && flush == NULL))
        return NUS_GPT_INVALID_ARGUMENT;
    if (gpt_ranges_overlap(partition_context,sizeof(*partition_context),
                           partition_device,sizeof(*partition_device)) ||
        gpt_ranges_overlap(partition_context,sizeof(*partition_context),
                           partition_info,sizeof(*partition_info)) ||
        gpt_ranges_overlap(partition_device,sizeof(*partition_device),
                           partition_info,sizeof(*partition_info)) ||
        gpt_ranges_overlap(partition_context,sizeof(*partition_context),
                           device,sizeof(*device)) ||
        gpt_ranges_overlap(partition_device,sizeof(*partition_device),
                           device,sizeof(*device)) ||
        gpt_ranges_overlap(partition_info,sizeof(*partition_info),
                           device,sizeof(*device)))
        return NUS_GPT_INVALID_ARGUMENT;

    status = nus_gpt_device_find_partition_by_partuuid(
        device,partuuid,partuuid_length,workspace,&selected);
    if (status != NUS_GPT_OK) return status;
    if (selected.block_count == 0u ||
        selected.first_lba >= device->total_blocks ||
        selected.block_count > device->total_blocks - selected.first_lba)
        return NUS_GPT_BAD_PARTITION;

    if (nus_partition_block_device_init(
        partition_context,device,selected.first_lba,selected.block_count,
        flush_context,flush,partition_device) != NUS_BLOCK_IO_OK)
        return NUS_GPT_BAD_PARTITION;

    *partition_info = selected;
    return NUS_GPT_OK;
}
