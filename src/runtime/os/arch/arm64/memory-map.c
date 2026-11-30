/* SPDX-License-Identifier: Apache-2.0 */
#include "memory-map.h"
#include "fdt-header.h"

static uint32_t rd32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}
static uint64_t rd64(const uint8_t *p) {
    return ((uint64_t)rd32(p) << 32) | rd32(p + 4);
}
static int valid(const nusantara_os_memory_extent_t *r) {
    return r->length != 0u && r->base <= UINT64_MAX - r->length;
}
static void sort(nusantara_os_memory_extent_t *a, size_t n) {
    size_t i;
    for (i = 1u; i < n; ++i) {
        nusantara_os_memory_extent_t v = a[i];
        size_t j = i;
        while (j != 0u && a[j - 1u].base > v.base) {
            a[j] = a[j - 1u];
            --j;
        }
        a[j] = v;
    }
}
static size_t merge(nusantara_os_memory_extent_t *a, size_t n) {
    size_t i, w = 0u;
    for (i = 0u; i < n; ++i) {
        if (w == 0u) {
            a[w++] = a[i];
        } else {
            uint64_t end = a[w - 1u].base + a[w - 1u].length;
            uint64_t next = a[i].base + a[i].length;
            if (a[i].base <= end) {
                if (next > end) a[w - 1u].length = next - a[w - 1u].base;
            } else {
                a[w++] = a[i];
            }
        }
    }
    return w;
}

nusantara_arm64_memory_map_status_t nusantara_arm64_fdt_extract_reserve_map(
    const void *input, size_t available,
    nusantara_os_memory_extent_t *out, size_t capacity, size_t *count) {
    const uint8_t *b = (const uint8_t *)input;
    uint32_t total, offset;
    size_t n = 0u;
    if (count != 0) *count = 0u;
    if (!input || !count || (capacity != 0u && !out))
        return NUSANTARA_ARM64_MEMORY_MAP_INVALID_ARGUMENT;
    if (nusantara_arm64_fdt_validate_header(input, available, &total) !=
        NUSANTARA_ARM64_FDT_OK)
        return NUSANTARA_ARM64_MEMORY_MAP_INVALID_FDT;
    offset = rd32(b + 16u);
    for (;;) {
        uint64_t base, length;
        if (offset > total || total - offset < 16u)
            return NUSANTARA_ARM64_MEMORY_MAP_INVALID_FDT;
        base = rd64(b + offset);
        length = rd64(b + offset + 8u);
        offset += 16u;
        if (base == 0u && length == 0u) break;
        if (length == 0u || base > UINT64_MAX - length)
            return NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE;
        if (n >= capacity) return NUSANTARA_ARM64_MEMORY_MAP_CAPACITY;
        out[n].base = base;
        out[n].length = length;
        ++n;
    }
    *count = n;
    return NUSANTARA_ARM64_MEMORY_MAP_OK;
}

nusantara_arm64_memory_map_status_t nusantara_arm64_memory_map_normalize(
    const nusantara_os_memory_extent_t *ram_in, size_t ram_count,
    const nusantara_os_memory_extent_t *reserved_in, size_t reserved_count,
    nusantara_os_memory_extent_t *ram_out, size_t ram_capacity,
    size_t *ram_out_count, nusantara_os_memory_extent_t *reserved_out,
    size_t reserved_capacity, size_t *reserved_out_count) {
    size_t i, ram_n, reserved_n, write_n = 0u;
    if (ram_out_count != 0) *ram_out_count = 0u;
    if (reserved_out_count != 0) *reserved_out_count = 0u;
    if (!ram_in || ram_count == 0u || !ram_out || !ram_out_count ||
        !reserved_out_count || (reserved_count != 0u &&
        (!reserved_in || !reserved_out)))
        return NUSANTARA_ARM64_MEMORY_MAP_INVALID_ARGUMENT;
    if (ram_count > ram_capacity || reserved_count > reserved_capacity)
        return NUSANTARA_ARM64_MEMORY_MAP_CAPACITY;
    for (i = 0u; i < ram_count; ++i)
        if (!valid(&ram_in[i])) return NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE;
    for (i = 0u; i < reserved_count; ++i)
        if (!valid(&reserved_in[i])) return NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE;

    for (i = 0u; i < ram_count; ++i) ram_out[i] = ram_in[i];
    for (i = 0u; i < reserved_count; ++i) reserved_out[i] = reserved_in[i];
    sort(ram_out, ram_count);
    sort(reserved_out, reserved_count);
    ram_n = merge(ram_out, ram_count);
    reserved_n = merge(reserved_out, reserved_count);

    /* Keep reservations only within one RAM extent; discard wholly external
     * ranges such as MMIO and reject ranges that bridge a physical RAM hole. */
    for (i = 0u; i < reserved_n; ++i) {
        uint64_t start = reserved_out[i].base;
        uint64_t end = start + reserved_out[i].length;
        size_t j, hits = 0u;
        uint64_t lo = 0u, hi = 0u;
        for (j = 0u; j < ram_n; ++j) {
            uint64_t ram_start = ram_out[j].base;
            uint64_t ram_end = ram_start + ram_out[j].length;
            uint64_t candidate_start = start > ram_start ? start : ram_start;
            uint64_t candidate_end = end < ram_end ? end : ram_end;
            if (candidate_start < candidate_end) {
                ++hits;
                lo = candidate_start;
                hi = candidate_end;
            }
        }
        if (hits > 1u) return NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE;
        if (hits == 1u) {
            reserved_out[write_n].base = lo;
            reserved_out[write_n].length = hi - lo;
            ++write_n;
        }
    }
    reserved_n = write_n;
    sort(reserved_out, reserved_n);
    reserved_n = merge(reserved_out, reserved_n);
    *ram_out_count = ram_n;
    *reserved_out_count = reserved_n;
    return NUSANTARA_ARM64_MEMORY_MAP_OK;
}
