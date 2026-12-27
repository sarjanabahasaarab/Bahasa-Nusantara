#ifndef NUSANTARA_COMPONENT_19_GPT_READER_H
#define NUSANTARA_COMPONENT_19_GPT_READER_H

#include <stddef.h>
#include <stdint.h>
#include "09-block-device-io.h"
#include "09-partition-block-device.h"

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
    NUS_GPT_PARTITION_OVERLAP,
    NUS_GPT_BAD_DISK_GUID,
    NUS_GPT_HEADER_MISMATCH,
    NUS_GPT_PARTITION_NOT_FOUND,
    NUS_GPT_PROTECTIVE_MBR_INVALID,
    NUS_GPT_DEVICE_IO_FAILED,
    NUS_GPT_WORKSPACE_TOO_SMALL
} nus_gpt_status;

typedef struct {
    uint8_t type_guid[16];
    uint8_t unique_guid[16];
    uint64_t first_lba;
    uint64_t last_lba;
    uint64_t block_count;
} nus_gpt_partition_info;

typedef struct {
    uint64_t current_lba;
    uint64_t backup_lba;
    uint64_t first_usable_lba;
    uint64_t last_usable_lba;
    uint64_t entries_lba;
    uint32_t entry_count;
    uint32_t entry_size;
    uint32_t entries_crc32;
    uint8_t disk_guid[16];
} nus_gpt_header_info;


typedef struct {
    uint8_t *sector_scratch;
    size_t sector_scratch_capacity;
    uint8_t *primary_header_scratch;
    size_t primary_header_capacity;
    uint8_t *backup_header_scratch;
    size_t backup_header_capacity;
    uint8_t *primary_entries_scratch;
    size_t primary_entries_capacity;
    uint8_t *backup_entries_scratch;
    size_t backup_entries_capacity;
} nus_gpt_device_workspace;

/* IEEE CRC-32 used by the UEFI GPT format. */
uint32_t nus_gpt_crc32(const void *data, size_t length);

/* Validate a primary (LBA 1) or backup (last LBA) GPT header. */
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

/*
 * Validate both GPT copies as one consistent disk layout. The entry arrays
 * must be independently CRC-valid and byte-identical. No disk I/O/allocation.
 */
nus_gpt_status nus_gpt_pair_validate(
    const uint8_t *primary_sector, const uint8_t *backup_sector,
    size_t sector_size, uint64_t disk_sectors,
    const uint8_t *primary_entries, const uint8_t *backup_entries,
    size_t entries_bytes, uint32_t *out_active_count);

/*
 * Validate both GPT copies and resolve a canonical PARTUUID string to one
 * active partition. The output is published only when the unique GUID matches.
 */
nus_gpt_status nus_gpt_find_partition_by_partuuid(
    const uint8_t *primary_sector, const uint8_t *backup_sector,
    size_t sector_size, uint64_t disk_sectors,
    const uint8_t *primary_entries, const uint8_t *backup_entries,
    size_t entries_bytes, const char *partuuid, size_t partuuid_length,
    nus_gpt_partition_info *out);

/*
 * Read-only physical-device GPT discovery. Validates the protective MBR,
 * both GPT headers and both CRC-valid entry arrays before resolving PARTUUID.
 * All memory is caller-owned workspace; no allocation or disk writes occur.
 */
nus_gpt_status nus_gpt_device_find_partition_by_partuuid(
    const nus_block_device *device,
    const char *partuuid, size_t partuuid_length,
    nus_gpt_device_workspace *workspace,
    nus_gpt_partition_info *out);

/*
 * Resolve and publish a bounded partition-relative block-device view.
 * Context and slice are updated only after protective MBR, both GPT copies,
 * and the requested PARTUUID have passed validation.
 */
nus_gpt_status nus_gpt_open_partition_by_partuuid(
    const nus_block_device *device,
    const char *partuuid, size_t partuuid_length,
    nus_gpt_device_workspace *workspace,
    nus_partition_block_device_context *partition_context,
    void *flush_context, nus_partition_flush_fn flush,
    nus_block_device *partition_device,
    nus_gpt_partition_info *partition_info);

#endif
