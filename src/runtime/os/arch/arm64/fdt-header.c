/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-header.h"

#define FDT_MAGIC UINT32_C(0xd00dfeed)
#define FDT_HEADER_SIZE 40u
#define FDT_VERSION_SUPPORTED 17u

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static int span_valid(uint32_t offset, uint32_t length, uint32_t total)
{
    return offset <= total && length <= total - offset;
}

static int spans_overlap(uint32_t a, uint32_t alen,
                         uint32_t b, uint32_t blen)
{
    return alen != 0u && blen != 0u &&
           a < b + blen && b < a + alen;
}

nusantara_arm64_fdt_status_t nusantara_arm64_fdt_validate_header(
    const void *blob, size_t available_bytes, uint32_t *total_size)
{
    const uint8_t *p = (const uint8_t *)blob;
    uint32_t total, structure_offset, strings_offset, reserve_offset;
    uint32_t strings_size, structure_size, version, last_compatible;
    uint32_t cursor, reserve_length;

    if (blob == 0 || total_size == 0)
        return NUSANTARA_ARM64_FDT_INVALID_ARGUMENT;
    if (available_bytes < FDT_HEADER_SIZE)
        return NUSANTARA_ARM64_FDT_TRUNCATED;
    if (read_be32(p) != FDT_MAGIC)
        return NUSANTARA_ARM64_FDT_BAD_MAGIC;

    total = read_be32(p + 4);
    structure_offset = read_be32(p + 8);
    strings_offset = read_be32(p + 12);
    reserve_offset = read_be32(p + 16);
    version = read_be32(p + 20);
    last_compatible = read_be32(p + 24);
    strings_size = read_be32(p + 32);
    structure_size = read_be32(p + 36);

    if (version < 17u || version > FDT_VERSION_SUPPORTED ||
        last_compatible > version || last_compatible > FDT_VERSION_SUPPORTED)
        return NUSANTARA_ARM64_FDT_BAD_VERSION;
    if (total < FDT_HEADER_SIZE || (uint64_t)total > (uint64_t)available_bytes)
        return NUSANTARA_ARM64_FDT_TRUNCATED;
    if (structure_offset < FDT_HEADER_SIZE || (structure_offset & 3u) != 0u ||
        (structure_size & 3u) != 0u ||
        reserve_offset < FDT_HEADER_SIZE || (reserve_offset & 7u) != 0u ||
        strings_offset < FDT_HEADER_SIZE || (strings_offset & 3u) != 0u ||
        !span_valid(structure_offset, structure_size, total) ||
        !span_valid(strings_offset, strings_size, total) ||
        reserve_offset >= total ||
        spans_overlap(structure_offset, structure_size,
                      strings_offset, strings_size))
        return NUSANTARA_ARM64_FDT_INVALID_LAYOUT;

    /* Each reserve-map record is two big-endian u64 values; 0,0 terminates. */
    cursor = reserve_offset;
    for (;;) {
        uint64_t address, size;
        unsigned i;
        if (!span_valid(cursor, 16u, total))
            return NUSANTARA_ARM64_FDT_INVALID_LAYOUT;
        address = 0u;
        size = 0u;
        for (i = 0u; i < 8u; ++i) {
            address = (address << 8) | p[cursor + i];
            size = (size << 8) | p[cursor + 8u + i];
        }
        cursor += 16u;
        if (address == 0u && size == 0u)
            break;
    }

    reserve_length = cursor - reserve_offset;
    if (spans_overlap(reserve_offset, reserve_length,
                      structure_offset, structure_size) ||
        spans_overlap(reserve_offset, reserve_length,
                      strings_offset, strings_size))
        return NUSANTARA_ARM64_FDT_INVALID_LAYOUT;

    *total_size = total;
    return NUSANTARA_ARM64_FDT_OK;
}
