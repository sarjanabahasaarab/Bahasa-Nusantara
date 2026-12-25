#ifndef NUSANTARA_COMPONENT_19_GPT_READER_H
#define NUSANTARA_COMPONENT_19_GPT_READER_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    NUS_GPT_OK = 0,
    NUS_GPT_INVALID_ARGUMENT,
    NUS_GPT_BAD_SIGNATURE,
    NUS_GPT_UNSUPPORTED_REVISION,
    NUS_GPT_BAD_HEADER_SIZE,
    NUS_GPT_BAD_HEADER_CRC,
    NUS_GPT_BAD_GEOMETRY,
    NUS_GPT_BAD_ENTRY_LAYOUT,
    NUS_GPT_TRUNCATED_ENTRIES,
    NUS_GPT_BAD_ENTRY_CRC,
    NUS_GPT_BAD_PARTITION,
    NUS_GPT_PARTITION_OVERLAP
} nus_gpt_status;

typedef struct {
    uint64_t current_lba;
    uint64_t backup_lba;
    uint64_t first_usable_lba;
    uint64_t last_usable_lba;
    uint64_t entries_lba;
    uint32_t entry_count;
    uint32_t entry_size;
    uint32_t entries_crc32;
} nus_gpt_header_info;

/* IEEE CRC-32 used by the UEFI GPT format. */
uint32_t nus_gpt_crc32(const void *data, size_t length);

/* Validate a GPT header sector without unaligned loads or allocation. */
nus_gpt_status nus_gpt_header_validate(
    const uint8_t *sector, size_t sector_size,
    uint64_t expected_header_lba, uint64_t disk_sectors,
    nus_gpt_header_info *out);

/*
 * Validate the complete entry array against the already-validated header.
 * Empty entries (zero type GUID) are ignored. Active entries must have
 * nonzero unique GUIDs, lie inside the usable LBA range, and not overlap.
 */
nus_gpt_status nus_gpt_entries_validate(
    const uint8_t *entries, size_t entries_bytes,
    const nus_gpt_header_info *header,
    uint32_t *out_active_count);

#endif
