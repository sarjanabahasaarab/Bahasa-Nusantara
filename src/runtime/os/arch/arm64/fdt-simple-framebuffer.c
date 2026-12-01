/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-simple-framebuffer.h"
#include "fdt-header.h"
#include "freestanding/string.h"

#define FDT_BEGIN_NODE 1u
#define FDT_END_NODE 2u
#define FDT_PROP 3u
#define FDT_NOP 4u
#define FDT_END 9u
#define FDT_MAX_DEPTH 32u

typedef struct fb_node {
    uint32_t parent_ac, parent_sc;
    uint32_t reg_off, reg_len, width, height, stride;
    uint8_t have_reg, have_width, have_height, have_stride;
    uint8_t compatible, disabled, have_status, have_format;
    nusantara_arm64_fdt_fb_format_t format;
} fb_node_t;

static uint32_t fb_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}
static uint64_t fb_cells(const uint8_t *p, uint32_t cells) {
    uint64_t value = 0u;
    uint32_t i;
    for (i = 0u; i < cells; ++i) value = (value << 32) | fb_be32(p + i * 4u);
    return value;
}
static size_t fb_cstring_length(const char *s) {
    size_t n = 0u;
    while (s[n] != '\0') ++n;
    return n;
}
static int fb_string_equal(const uint8_t *p, uint32_t length, const char *s) {
    size_t n = fb_cstring_length(s);
    return n + 1u == length && memcmp(p, s, n + 1u) == 0;
}
static int fb_compatible_has(const uint8_t *p, uint32_t length,
                             const char *wanted) {
    uint32_t offset = 0u;
    while (offset < length) {
        const uint8_t *end = (const uint8_t *)memchr(p + offset, 0, length - offset);
        uint32_t item_length;
        if (end == 0) return -1;
        item_length = (uint32_t)(end - (p + offset)) + 1u;
        if (fb_string_equal(p + offset, item_length, wanted)) return 1;
        offset += item_length;
    }
    return 0;
}
static int fb_property_name(const uint8_t *strings, uint32_t strings_len,
                            uint32_t offset, const char *wanted) {
    if (offset >= strings_len) return 0;
    if (memchr(strings + offset, 0, strings_len - offset) == 0) return 0;
    return strcmp((const char *)(strings + offset), wanted) == 0;
}
static int fb_format(const uint8_t *p, uint32_t length,
                     nusantara_arm64_fdt_fb_format_t *format) {
    if (fb_string_equal(p, length, "a8r8g8b8"))
        *format = NUSANTARA_ARM64_FDT_FB_A8R8G8B8;
    else if (fb_string_equal(p, length, "x8r8g8b8"))
        *format = NUSANTARA_ARM64_FDT_FB_X8R8G8B8;
    else if (fb_string_equal(p, length, "a8b8g8r8"))
        *format = NUSANTARA_ARM64_FDT_FB_A8B8G8R8;
    else if (fb_string_equal(p, length, "x8b8g8r8"))
        *format = NUSANTARA_ARM64_FDT_FB_X8B8G8R8;
    else return 0;
    return 1;
}

static int fb_probe_impl(
    const void *input, size_t available_bytes, uint64_t page_size,
    nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_os_memory_extent_t *reservation, int *compatible_seen)
{
    const uint8_t *blob = (const uint8_t *)input, *strings;
    fb_node_t stack[FDT_MAX_DEPTH];
    uint32_t total, structure_off, structure_len, strings_off, strings_len;
    uint32_t pos, end;
    uint32_t depth = 0u;
    unsigned matches = 0u;
    int root_seen = 0, root_closed = 0, terminated = 0;

    if (compatible_seen != 0) *compatible_seen = 0;
    if (framebuffer != 0) memset(framebuffer, 0, sizeof(*framebuffer));
    if (reservation != 0) {
        reservation->base = 0u;
        reservation->length = 0u;
    }
    if (input == 0 || framebuffer == 0 || reservation == 0 ||
        nusantara_arm64_fdt_validate_header(input, available_bytes, &total) !=
            NUSANTARA_ARM64_FDT_OK) return -1;

    structure_off = fb_be32(blob + 8u);
    strings_off = fb_be32(blob + 12u);
    strings_len = fb_be32(blob + 32u);
    structure_len = fb_be32(blob + 36u);
    if (structure_off > total || structure_len > total - structure_off ||
        strings_off > total || strings_len > total - strings_off) return -1;
    strings = blob + strings_off;
    pos = structure_off;
    end = structure_off + structure_len;

    while (pos < end) {
        uint32_t token;
        if (end - pos < 4u) return -1;
        token = fb_be32(blob + pos);
        pos += 4u;
        if (token == FDT_BEGIN_NODE) {
            uint32_t name_start = pos, name_length = 0u, name_end, padding;
            if (depth >= FDT_MAX_DEPTH || (depth == 0u && root_seen)) return -1;
            while (pos < end && blob[pos] != 0u) { ++pos; ++name_length; }
            if (pos >= end || name_length >= 64u) return -1;
            if (depth == 0u) {
                if (name_length != 0u) return -1;
                root_seen = 1u;
            }
            memset(&stack[depth], 0, sizeof(stack[depth]));
            if (depth == 0u) {
                stack[depth].parent_ac = 2u;
                stack[depth].parent_sc = 1u;
            } else {
                /* A child's reg encoding is defined by its parent's cells. */
                stack[depth].parent_ac = stack[depth - 1u].parent_ac;
                stack[depth].parent_sc = stack[depth - 1u].parent_sc;
            }
            (void)name_start;
            name_end = pos + 1u;
            padding = (4u - (name_end & 3u)) & 3u;
            if (name_end > end || padding > end - name_end) return -1;
            pos = name_end + padding;
            ++depth;
        } else if (token == FDT_END_NODE) {
            fb_node_t *node;
            if (depth == 0u) return -1;
            node = &stack[depth - 1u];
            if (node->compatible) {
                nusantara_arm64_fdt_framebuffer_t candidate;
                uint64_t base, size;
                uint32_t tuple;
                if (node->disabled || !node->have_reg || !node->have_width ||
                    !node->have_height || !node->have_stride ||
                    !node->have_format) return -1;
                if ((node->parent_ac != 1u && node->parent_ac != 2u) ||
                    (node->parent_sc != 1u && node->parent_sc != 2u)) return -1;
                tuple = (node->parent_ac + node->parent_sc) * 4u;
                if (node->reg_len != tuple) return -1;
                base = fb_cells(blob + node->reg_off, node->parent_ac);
                size = fb_cells(blob + node->reg_off + node->parent_ac * 4u,
                                node->parent_sc);
                candidate.physical_base = base;
                candidate.byte_length = size;
                candidate.width = node->width;
                candidate.height = node->height;
                candidate.stride = node->stride;
                candidate.format = node->format;
                if (!nusantara_arm64_fdt_framebuffer_validate(
                        &candidate, page_size, reservation)) return -1;
                *framebuffer = candidate;
                ++matches;
            }
            --depth;
            if (depth == 0u) root_closed = 1;
        } else if (token == FDT_PROP) {
            uint32_t length, nameoff, padded;
            fb_node_t *node;
            const uint8_t *value;
            if (depth == 0u || end - pos < 8u) return -1;
            length = fb_be32(blob + pos);
            nameoff = fb_be32(blob + pos + 4u);
            pos += 8u;
            if (length > UINT32_MAX - 3u) return -1;
            padded = (length + 3u) & ~3u;
            if (padded > end - pos || nameoff >= strings_len) return -1;
            value = blob + pos;
            node = &stack[depth - 1u];
            if (fb_property_name(strings, strings_len, nameoff, "compatible")) {
                if (node->compatible || length == 0u) return -1;
                {
                    int compatible_match = fb_compatible_has(
                        value, length, "simple-framebuffer");
                    if (compatible_match < 0) return -1;
                    node->compatible = (uint8_t)compatible_match;
                    if (node->compatible && compatible_seen != 0)
                        *compatible_seen = 1;
                }
            } else if (fb_property_name(strings, strings_len, nameoff, "reg")) {
                if (node->have_reg) return -1;
                node->have_reg = 1u; node->reg_off = pos; node->reg_len = length;
            } else if (fb_property_name(strings, strings_len, nameoff, "width")) {
                if (node->have_width || length != 4u) return -1;
                node->have_width = 1u; node->width = fb_be32(value);
            } else if (fb_property_name(strings, strings_len, nameoff, "height")) {
                if (node->have_height || length != 4u) return -1;
                node->have_height = 1u; node->height = fb_be32(value);
            } else if (fb_property_name(strings, strings_len, nameoff, "stride")) {
                if (node->have_stride || length != 4u) return -1;
                node->have_stride = 1u; node->stride = fb_be32(value);
            } else if (fb_property_name(strings, strings_len, nameoff, "format")) {
                if (node->have_format || !fb_format(value, length, &node->format))
                    return -1;
                node->have_format = 1u;
            } else if (fb_property_name(strings, strings_len, nameoff, "status")) {
                if (node->have_status) return -1;
                node->have_status = 1u;
                if (!fb_string_equal(value, length, "okay") &&
                    !fb_string_equal(value, length, "ok"))
                    node->disabled = 1u;
            } else if (fb_property_name(strings, strings_len, nameoff,
                                        "#address-cells")) {
                if (length != 4u) return -1;
                node->parent_ac = fb_be32(value);
            } else if (fb_property_name(strings, strings_len, nameoff,
                                        "#size-cells")) {
                if (length != 4u) return -1;
                node->parent_sc = fb_be32(value);
            }
            pos += padded;
        } else if (token == FDT_NOP) {
            continue;
        } else if (token == FDT_END) {
            if (depth != 0u || !root_seen || !root_closed || pos != end)
                return -1;
            terminated = 1;
            break;
        } else return -1;
    }
    if (!terminated) return -1;
    if (matches != 1u) {
        memset(framebuffer, 0, sizeof(*framebuffer));
        reservation->base = 0u;
        reservation->length = 0u;
        return (compatible_seen != 0 && *compatible_seen == 0) ? 0 : -1;
    }
    return 1;
}


nusantara_arm64_fdt_fb_result_t nusantara_arm64_fdt_probe_simple_framebuffer(
    const void *blob, size_t available_bytes, uint64_t page_size,
    nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_os_memory_extent_t *reservation)
{
    int seen = 0;
    int result = fb_probe_impl(blob, available_bytes, page_size, framebuffer,
                               reservation, &seen);
    if (result > 0) return NUSANTARA_ARM64_FDT_FB_VALID;
    if (result == 0 && !seen) return NUSANTARA_ARM64_FDT_FB_NOT_FOUND;
    return NUSANTARA_ARM64_FDT_FB_INVALID;
}

int nusantara_arm64_fdt_find_simple_framebuffer(
    const void *blob, size_t available_bytes, uint64_t page_size,
    nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_os_memory_extent_t *reservation)
{
    return nusantara_arm64_fdt_probe_simple_framebuffer(
        blob, available_bytes, page_size, framebuffer, reservation) ==
        NUSANTARA_ARM64_FDT_FB_VALID;
}
