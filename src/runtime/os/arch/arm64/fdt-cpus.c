/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-cpus.h"
#include "fdt-header.h"
#include "freestanding/string.h"

#define FDT_BEGIN_NODE 1u
#define FDT_END_NODE 2u
#define FDT_PROP 3u
#define FDT_NOP 4u
#define FDT_END 9u
#define FDT_MAX_DEPTH 32u

typedef struct cpu_node {
    char name[64];
    uint32_t address_cells;
    uint32_t reg_offset, reg_length;
    uint8_t in_cpus, is_cpu, have_device_type, have_reg, disabled, have_status;
    uint8_t have_enable_method, have_address_cells, psci;
} cpu_node_t;

static uint32_t cpu_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
static uint64_t cpu_cells(const uint8_t *p, uint32_t cells) {
    uint64_t value = 0u;
    uint32_t i;
    for (i = 0u; i < cells; ++i)
        value = (value << 32) | cpu_be32(p + i * 4u);
    return value;
}
static int cpu_string_is(const uint8_t *p, uint32_t length,
                         const char *wanted, uint32_t wanted_length) {
    return length == wanted_length &&
           memcmp(p, wanted, wanted_length) == 0;
}
static int cpu_property_name(const uint8_t *strings, uint32_t strings_length,
                             uint32_t offset, const char *wanted) {
    if (offset >= strings_length ||
        memchr(strings + offset, 0, strings_length - offset) == 0)
        return 0;
    return strcmp((const char *)(strings + offset), wanted) == 0;
}

int nusantara_arm64_fdt_enumerate_cpus(
    const void *input, size_t available_bytes,
    nusantara_arm64_fdt_cpu_t *cpus, size_t capacity, size_t *count)
{
    const uint8_t *blob = (const uint8_t *)input, *strings;
    cpu_node_t stack[FDT_MAX_DEPTH];
    uint32_t total, structure_offset, structure_length, strings_offset;
    uint32_t strings_length, position, end, depth = 0u;
    size_t found = 0u;
    int root_seen = 0, root_closed = 0, ended = 0, cpus_seen = 0;

    if (count != 0) *count = 0u;
    if (input == 0 || count == 0 || (capacity != 0u && cpus == 0) ||
        nusantara_arm64_fdt_validate_header(input, available_bytes, &total) !=
            NUSANTARA_ARM64_FDT_OK)
        return 0;

    structure_offset = cpu_be32(blob + 8u);
    strings_offset = cpu_be32(blob + 12u);
    strings_length = cpu_be32(blob + 32u);
    structure_length = cpu_be32(blob + 36u);
    if (structure_offset > total ||
        structure_length > total - structure_offset ||
        strings_offset > total || strings_length > total - strings_offset)
        return 0;
    strings = blob + strings_offset;
    position = structure_offset;
    end = structure_offset + structure_length;

    while (position < end) {
        uint32_t token;
        if (end - position < 4u) return 0;
        token = cpu_be32(blob + position);
        position += 4u;
        if (token == FDT_BEGIN_NODE) {
            uint32_t start = position, length = 0u, name_end, padding;
            if (depth >= FDT_MAX_DEPTH || (depth == 0u && root_seen))
                return 0;
            while (position < end && blob[position] != 0u) {
                ++position;
                ++length;
            }
            if (position >= end || length >= sizeof(stack[0].name))
                return 0;
            if (depth == 0u) {
                if (length != 0u) return 0;
                root_seen = 1;
            }
            memset(&stack[depth], 0, sizeof(stack[depth]));
            if (length != 0u) memcpy(stack[depth].name, blob + start, length);
            if (depth == 0u) {
                stack[depth].address_cells = 2u;
            } else {
                stack[depth].address_cells = stack[depth - 1u].address_cells;
                stack[depth].in_cpus =
                    (uint8_t)(depth == 2u && stack[depth - 1u].in_cpus);
            }
            if (depth == 1u &&
                strcmp(stack[depth].name, "cpus") == 0) {
                if (cpus_seen) return 0;
                cpus_seen = 1;
                stack[depth].in_cpus = 1u;
            }
            if (depth == 2u && stack[depth].in_cpus) {
                /* Only immediate children of /cpus are CPU candidates. */
                stack[depth].in_cpus = 2u;
            }
            name_end = position + 1u;
            padding = (4u - (name_end & 3u)) & 3u;
            if (name_end > end || padding > end - name_end) return 0;
            position = name_end + padding;
            ++depth;
        } else if (token == FDT_END_NODE) {
            cpu_node_t *node;
            if (depth == 0u) return 0;
            node = &stack[depth - 1u];
            if (node->in_cpus == 2u && node->is_cpu) {
                uint64_t mpidr;
                size_t i;
                if (!node->have_reg || !stack[depth - 2u].have_address_cells ||
                    (node->address_cells != 1u && node->address_cells != 2u) ||
                    node->reg_length != node->address_cells * 4u ||
                    found >= capacity)
                    return 0;
                mpidr = cpu_cells(blob + node->reg_offset,
                                  node->address_cells);
                for (i = 0u; i < found; ++i)
                    if (cpus[i].mpidr == mpidr) return 0;
                cpus[found].mpidr = mpidr;
                cpus[found].enabled = (uint8_t)!node->disabled;
                cpus[found].psci = node->psci;
                ++found;
            }
            --depth;
            if (depth == 0u) root_closed = 1;
        } else if (token == FDT_PROP) {
            uint32_t length, name_offset, padded;
            cpu_node_t *node;
            const uint8_t *value;
            if (depth == 0u || end - position < 8u) return 0;
            length = cpu_be32(blob + position);
            name_offset = cpu_be32(blob + position + 4u);
            position += 8u;
            if (length > UINT32_MAX - 3u) return 0;
            padded = (length + 3u) & ~3u;
            if (padded > end - position || name_offset >= strings_length ||
                memchr(strings + name_offset, 0,
                       strings_length - name_offset) == 0)
                return 0;
            value = blob + position;
            node = &stack[depth - 1u];
            if (node->in_cpus == 1u &&
                cpu_property_name(strings, strings_length, name_offset,
                                  "#address-cells")) {
                if (length != 4u || node->have_address_cells) return 0;
                node->have_address_cells = 1u;
                node->address_cells = cpu_be32(value);
            } else if (node->in_cpus == 2u &&
                cpu_property_name(strings, strings_length, name_offset,
                                  "device_type")) {
                if (node->have_device_type) return 0;
                node->have_device_type = 1u;
                node->is_cpu = (uint8_t)cpu_string_is(
                    value, length, "cpu", 4u);
            } else if (node->in_cpus == 2u &&
                cpu_property_name(strings, strings_length, name_offset,
                                  "reg")) {
                if (node->have_reg) return 0;
                node->have_reg = 1u;
                node->reg_offset = position;
                node->reg_length = length;
            } else if (node->in_cpus == 2u &&
                cpu_property_name(strings, strings_length, name_offset,
                                  "status")) {
                if (node->have_status) return 0;
                node->have_status = 1u;
                if (!cpu_string_is(value, length, "okay", 5u) &&
                    !cpu_string_is(value, length, "ok", 3u))
                    node->disabled = 1u;
            } else if (node->in_cpus == 2u &&
                cpu_property_name(strings, strings_length, name_offset,
                                  "enable-method")) {
                if (node->have_enable_method) return 0;
                node->have_enable_method = 1u;
                node->psci = (uint8_t)cpu_string_is(
                    value, length, "psci", 5u);
            }
            position += padded;
        } else if (token == FDT_NOP) {
            continue;
        } else if (token == FDT_END) {
            if (depth != 0u || !root_seen || !root_closed ||
                position != end)
                return 0;
            ended = 1;
            break;
        } else {
            return 0;
        }
    }
    if (!ended || depth != 0u || !cpus_seen || found == 0u) return 0;
    *count = found;
    return 1;
}
