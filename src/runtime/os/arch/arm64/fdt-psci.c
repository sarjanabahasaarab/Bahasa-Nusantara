/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-psci.h"
#include "fdt-header.h"
#include "freestanding/string.h"

#define FDT_BEGIN_NODE 1u
#define FDT_END_NODE 2u
#define FDT_PROP 3u
#define FDT_NOP 4u
#define FDT_END 9u
#define FDT_MAX_DEPTH 32u

typedef struct psci_node {
    uint8_t target, have_compatible, have_method, have_status;
    uint8_t supported, disabled;
    nusantara_arm64_psci_conduit_t conduit;
} psci_node_t;

static uint32_t psci_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
static int psci_property_name(const uint8_t *strings, uint32_t length,
                              uint32_t offset, const char *wanted) {
    return offset < length &&
        memchr(strings + offset, 0, length - offset) != 0 &&
        strcmp((const char *)(strings + offset), wanted) == 0;
}
static int psci_string(const uint8_t *value, uint32_t length,
                       const char *wanted, uint32_t wanted_length) {
    return length == wanted_length &&
           memcmp(value, wanted, wanted_length) == 0;
}
static size_t psci_string_length(const char *text) {
    size_t length = 0u;
    while (text[length] != '\0') ++length;
    return length;
}
static int psci_compatible(const uint8_t *value, uint32_t length) {
    static const char *const supported[] = {
        "arm,psci-1.1", "arm,psci-1.0", "arm,psci-0.2"
    };
    uint32_t offset = 0u;
    while (offset < length) {
        const uint8_t *terminator = (const uint8_t *)
            memchr(value + offset, 0, length - offset);
        uint32_t item_length, i;
        if (terminator == 0 || terminator == value + offset) return -1;
        item_length = (uint32_t)(terminator - (value + offset)) + 1u;
        for (i = 0u; i < sizeof(supported) / sizeof(supported[0]); ++i) {
            size_t n = psci_string_length(supported[i]) + 1u;
            if (item_length == n &&
                memcmp(value + offset, supported[i], n) == 0)
                return 1;
        }
        offset += item_length;
    }
    return length == 0u ? -1 : 0;
}

nusantara_arm64_fdt_psci_status_t nusantara_arm64_fdt_get_psci_conduit(
    const void *input, size_t available_bytes,
    nusantara_arm64_psci_conduit_t *conduit)
{
    const uint8_t *blob = (const uint8_t *)input, *strings;
    psci_node_t stack[FDT_MAX_DEPTH];
    uint32_t total, structure_offset, structure_length, strings_offset;
    uint32_t strings_length, position, end, depth = 0u;
    int root_seen = 0, root_closed = 0, ended = 0, psci_seen = 0;
    int result = NUSANTARA_ARM64_FDT_PSCI_NOT_FOUND;

    if (conduit != 0) *conduit = (nusantara_arm64_psci_conduit_t)0;
    if (input == 0 || conduit == 0)
        return NUSANTARA_ARM64_FDT_PSCI_INVALID_ARGUMENT;
    if (nusantara_arm64_fdt_validate_header(input, available_bytes, &total) !=
        NUSANTARA_ARM64_FDT_OK)
        return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;

    structure_offset = psci_be32(blob + 8u);
    strings_offset = psci_be32(blob + 12u);
    strings_length = psci_be32(blob + 32u);
    structure_length = psci_be32(blob + 36u);
    if (structure_offset > total || structure_length > total - structure_offset ||
        strings_offset > total || strings_length > total - strings_offset)
        return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
    strings = blob + strings_offset;
    position = structure_offset;
    end = structure_offset + structure_length;

    while (position < end) {
        uint32_t token;
        if (end - position < 4u) return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
        token = psci_be32(blob + position);
        position += 4u;
        if (token == FDT_BEGIN_NODE) {
            uint32_t length = 0u, name_end, padding;
            if (depth >= FDT_MAX_DEPTH || (depth == 0u && root_seen))
                return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
            while (position < end && blob[position] != 0u) {
                ++position; ++length;
            }
            if (position >= end || length >= 64u)
                return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
            if (depth == 0u) {
                if (length != 0u) return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
                root_seen = 1;
            }
            memset(&stack[depth], 0, sizeof(stack[depth]));
            if (depth == 1u && length == 4u &&
                memcmp(blob + position - length, "psci", 4u) == 0) {
                if (psci_seen) return NUSANTARA_ARM64_FDT_PSCI_INVALID_NODE;
                psci_seen = 1;
                stack[depth].target = 1u;
            }
            name_end = position + 1u;
            padding = (4u - (name_end & 3u)) & 3u;
            if (name_end > end || padding > end - name_end)
                return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
            position = name_end + padding;
            ++depth;
        } else if (token == FDT_END_NODE) {
            psci_node_t *node;
            if (depth == 0u) return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
            node = &stack[depth - 1u];
            if (node->target) {
                if (node->disabled) {
                    result = NUSANTARA_ARM64_FDT_PSCI_NOT_FOUND;
                } else if (!node->have_compatible || !node->have_method) {
                    return NUSANTARA_ARM64_FDT_PSCI_INVALID_NODE;
                } else if (!node->supported) {
                    return NUSANTARA_ARM64_FDT_PSCI_UNSUPPORTED;
                } else {
                    *conduit = node->conduit;
                    result = NUSANTARA_ARM64_FDT_PSCI_OK;
                }
            }
            --depth;
            if (depth == 0u) root_closed = 1;
        } else if (token == FDT_PROP) {
            uint32_t length, name_offset, padded;
            psci_node_t *node;
            const uint8_t *value;
            if (depth == 0u || end - position < 8u)
                return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
            length = psci_be32(blob + position);
            name_offset = psci_be32(blob + position + 4u);
            position += 8u;
            if (length > UINT32_MAX - 3u) return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
            padded = (length + 3u) & ~3u;
            if (padded > end - position || name_offset >= strings_length ||
                memchr(strings + name_offset, 0, strings_length - name_offset) == 0)
                return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
            value = blob + position;
            node = &stack[depth - 1u];
            if (node->target && psci_property_name(strings, strings_length,
                                                   name_offset, "compatible")) {
                int compatible;
                if (node->have_compatible) return NUSANTARA_ARM64_FDT_PSCI_INVALID_NODE;
                node->have_compatible = 1u;
                compatible = psci_compatible(value, length);
                if (compatible < 0) return NUSANTARA_ARM64_FDT_PSCI_INVALID_NODE;
                node->supported = (uint8_t)compatible;
            } else if (node->target && psci_property_name(strings, strings_length,
                                                          name_offset, "method")) {
                if (node->have_method) return NUSANTARA_ARM64_FDT_PSCI_INVALID_NODE;
                node->have_method = 1u;
                if (psci_string(value, length, "hvc", 4u))
                    node->conduit = NUSANTARA_ARM64_PSCI_CONDUIT_HVC;
                else if (psci_string(value, length, "smc", 4u))
                    node->conduit = NUSANTARA_ARM64_PSCI_CONDUIT_SMC;
                else
                    return NUSANTARA_ARM64_FDT_PSCI_UNSUPPORTED;
            } else if (node->target && psci_property_name(strings, strings_length,
                                                          name_offset, "status")) {
                if (node->have_status) return NUSANTARA_ARM64_FDT_PSCI_INVALID_NODE;
                node->have_status = 1u;
                if (!psci_string(value, length, "okay", 5u) &&
                    !psci_string(value, length, "ok", 3u))
                    node->disabled = 1u;
            }
            position += padded;
        } else if (token == FDT_NOP) {
            continue;
        } else if (token == FDT_END) {
            if (depth != 0u || !root_seen || !root_closed || position != end)
                return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
            ended = 1;
            break;
        } else {
            return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
        }
    }
    if (!ended || depth != 0u) return NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT;
    return result;
}
