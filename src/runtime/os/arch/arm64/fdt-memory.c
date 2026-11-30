/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-memory.h"
#include "fdt-header.h"
#include "freestanding/string.h"

#define FDT_BEGIN_NODE 1u
#define FDT_END_NODE 2u
#define FDT_PROP 3u
#define FDT_NOP 4u
#define FDT_END 9u
#define FDT_MAX_DEPTH 32u

typedef struct node_state {
    char name[64];
    uint32_t address_cells, size_cells;
    uint32_t reg_offset, reg_length;
    uint8_t has_reg, is_memory, is_reserved_root, under_reserved;
    uint8_t has_address_cells, has_size_cells, has_device_type;
} node_state_t;

static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}
static uint64_t read_cells(const uint8_t *p, uint32_t cells) {
    uint64_t v = 0u;
    uint32_t i;
    for (i = 0u; i < cells; ++i) v = (v << 32) | be32(p + i * 4u);
    return v;
}
static int add_reg_ranges(const uint8_t *blob, uint32_t data_offset,
    uint32_t data_length, uint32_t address_cells, uint32_t size_cells,
    nusantara_os_memory_extent_t *out, size_t capacity, size_t *count)
{
    uint32_t tuple_bytes, pos;
    if ((address_cells != 1u && address_cells != 2u) ||
        (size_cells != 1u && size_cells != 2u)) return 0;
    tuple_bytes = (address_cells + size_cells) * 4u;
    if (data_length == 0u || data_length % tuple_bytes != 0u) return 0;
    for (pos = 0u; pos < data_length; pos += tuple_bytes) {
        uint64_t base = read_cells(blob + data_offset + pos, address_cells);
        uint64_t size = read_cells(blob + data_offset + pos + address_cells * 4u,
                                   size_cells);
        if (size == 0u || base > UINT64_MAX - size || *count >= capacity)
            return 0;
        out[*count].base = base;
        out[*count].length = size;
        ++*count;
    }
    return 1;
}

int nusantara_arm64_fdt_extract_memory(
    const void *input, size_t available_bytes,
    nusantara_os_memory_extent_t *memory, size_t memory_capacity,
    nusantara_os_memory_extent_t *reserved, size_t reserved_capacity,
    nusantara_arm64_fdt_memory_result_t *result)
{
    const uint8_t *blob = (const uint8_t *)input;
    node_state_t stack[FDT_MAX_DEPTH];
    uint32_t total, structure_off, structure_len, strings_off, strings_len;
    uint32_t pos, depth = 0u;
    size_t memory_count = 0u, reserved_count = 0u;
    int ended = 0, root_seen = 0, root_closed = 0;

    /* Failure must never leave counts from an earlier successful extraction. */
    if (result != 0) {
        result->memory_count = 0u;
        result->reserved_count = 0u;
    }
    if (input == 0 || result == 0 ||
        (memory_capacity != 0u && memory == 0) ||
        (reserved_capacity != 0u && reserved == 0) ||
        nusantara_arm64_fdt_validate_header(input, available_bytes, &total) !=
            NUSANTARA_ARM64_FDT_OK) return 0;

    structure_off = be32(blob + 8u);
    strings_off = be32(blob + 12u);
    strings_len = be32(blob + 32u);
    structure_len = be32(blob + 36u);
    if (structure_off > total || structure_len > total - structure_off ||
        strings_off > total || strings_len > total - strings_off) return 0;

    pos = structure_off;
    while (pos < structure_off + structure_len) {
        uint32_t token;
        /* A structure block may end with fewer than four bytes; never read
         * a token past its declared boundary, even if the FDT total is larger. */
        if (structure_off + structure_len - pos < 4u) return 0;
        token = be32(blob + pos);
        pos += 4u;
        if (token == FDT_BEGIN_NODE) {
            uint32_t start = pos, n = 0u;
            if (depth >= FDT_MAX_DEPTH) return 0;
            if (depth == 0u && root_seen) return 0;
            while (pos < structure_off + structure_len && blob[pos] != 0u) {
                ++pos; ++n;
            }
            if (pos >= structure_off + structure_len || n >= sizeof(stack[0].name))
                return 0;
            if (depth == 0u) {
                /* The FDT structure has exactly one root node, named "". */
                if (n != 0u) return 0;
                root_seen = 1;
            }
            memset(&stack[depth], 0, sizeof(stack[depth]));
            memcpy(stack[depth].name, blob + start, n);
            if (depth == 0u) {
                stack[depth].address_cells = 2u;
                stack[depth].size_cells = 1u;
            } else {
                stack[depth].address_cells = stack[depth-1u].address_cells;
                stack[depth].size_cells = stack[depth-1u].size_cells;
                stack[depth].under_reserved =
                    stack[depth-1u].is_reserved_root;
            }
            stack[depth].is_reserved_root =
                (depth == 1u && strcmp(stack[depth].name, "reserved-memory") == 0);
            {
                uint32_t name_end = pos + 1u;
                uint32_t padding = (4u - (name_end & 3u)) & 3u;
                uint32_t structure_end = structure_off + structure_len;
                /* Avoid pos + 4 alignment arithmetic: it can wrap near the
                 * 32-bit FDT address-space limit. Check remaining bytes first. */
                if (name_end > structure_end ||
                    padding > structure_end - name_end) return 0;
                pos = name_end + padding;
            }
            ++depth;
        } else if (token == FDT_END_NODE) {
            node_state_t *node;
            if (depth == 0u) return 0;
            node = &stack[depth - 1u];
            if (node->has_reg &&
                (node->is_memory || node->under_reserved)) {
                uint32_t ac = node->address_cells, sc = node->size_cells;
                if (node->under_reserved && depth >= 2u) {
                    ac = stack[depth - 2u].address_cells;
                    sc = stack[depth - 2u].size_cells;
                } else if (node->is_memory && depth >= 2u) {
                    ac = stack[0].address_cells;
                    sc = stack[0].size_cells;
                }
                if (node->under_reserved) {
                    if (!add_reg_ranges(blob, node->reg_offset, node->reg_length,
                        ac, sc, reserved, reserved_capacity, &reserved_count))
                        return 0;
                } else if (!add_reg_ranges(blob, node->reg_offset,
                    node->reg_length, ac, sc, memory, memory_capacity,
                    &memory_count)) return 0;
            }
            --depth;
            if (depth == 0u) root_closed = 1;
        } else if (token == FDT_PROP) {
            uint32_t len, nameoff, padded;
            const uint8_t *name;
            node_state_t *node;
            if (depth == 0u || pos > structure_off + structure_len ||
                structure_off + structure_len - pos < 8u)
                return 0;
            len = be32(blob + pos); nameoff = be32(blob + pos + 4u);
            pos += 8u;
            padded = (len + 3u) & ~3u;
            if (padded < len || pos > structure_off + structure_len ||
                padded > structure_off + structure_len - pos ||
                nameoff >= strings_len) return 0;
            name = blob + strings_off + nameoff;
            if (memchr(name, 0, strings_len - nameoff) == 0) return 0;
            node = &stack[depth - 1u];
            if (strcmp((const char *)name, "#address-cells") == 0) {
                if (len != 4u || node->has_address_cells) return 0;
                node->has_address_cells = 1u;
                node->address_cells = be32(blob + pos);
            } else if (strcmp((const char *)name, "#size-cells") == 0) {
                if (len != 4u || node->has_size_cells) return 0;
                node->has_size_cells = 1u;
                node->size_cells = be32(blob + pos);
            } else if (strcmp((const char *)name, "reg") == 0) {
                if (node->has_reg) return 0;
                node->has_reg = 1u;
                node->reg_offset = pos;
                node->reg_length = len;
            } else if (strcmp((const char *)name, "device_type") == 0) {
                if (node->has_device_type) return 0;
                node->has_device_type = 1u;
                if (len == 7u && memcmp(blob + pos, "memory", 7u) == 0)
                    node->is_memory = 1u;
            }
            pos += padded;
        } else if (token == FDT_NOP) {
            continue;
        } else if (token == FDT_END) {
            if (depth != 0u || !root_seen || !root_closed ||
                pos != structure_off + structure_len) return 0;
            ended = 1;
            break;
        } else {
            return 0;
        }
    }
    if (!ended || depth != 0u || memory_count == 0u) return 0;
    result->memory_count = memory_count;
    result->reserved_count = reserved_count;
    return 1;
}
