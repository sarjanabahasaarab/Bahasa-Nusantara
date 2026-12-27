/* SPDX-License-Identifier: Apache-2.0 */
#include "initramfs-native-boot.h"
#include "x86-bootstrap-direct-map.h"
#include "../../components/09-multiboot2-module.h"
#include "../../components/09-initramfs-newc.h"
#include <stdint.h>
#define FREE_COUNT ((volatile uint32_t *)(uintptr_t)0x00279000u)
#define FREE_BITMAP ((volatile uint8_t *)(uintptr_t)0x00279100u)
#define ALLOC_BITMAP ((volatile uint8_t *)(uintptr_t)0x0027a100u)
#define FRAME_COUNT 0x4000u
#define PAGE_SIZE 0x1000u
static int bit_set(volatile const uint8_t *map, uint32_t i) {
    return (map[i >> 3] & (uint8_t)(1u << (i & 7u))) != 0u;
}
static void bit_clear(volatile uint8_t *map, uint32_t i) {
    map[i >> 3] = (uint8_t)(map[i >> 3] & (uint8_t)~(uint8_t)(1u << (i & 7u)));
}
static int reserve_range(uint64_t start, uint64_t end) {
    uint64_t first, limit, i;
    uint32_t remove = 0u;
    if (start == 0u || end <= start ||
        end > NUS_X86_64_BOOTSTRAP_DIRECT_MAP_LIMIT ||
        end > UINT64_MAX - (PAGE_SIZE - 1u)) return -1;
    first = (start & ~(uint64_t)(PAGE_SIZE - 1u)) / PAGE_SIZE;
    limit = ((end + PAGE_SIZE - 1u) & ~(uint64_t)(PAGE_SIZE - 1u)) / PAGE_SIZE;
    if (limit <= first || limit > FRAME_COUNT) return -1;
    for (i = first; i < limit; ++i) {
        uint32_t frame = (uint32_t)i;
        if (bit_set(ALLOC_BITMAP, frame)) return -2;
        if (bit_set(FREE_BITMAP, frame)) ++remove;
    }
    if (*FREE_COUNT < remove) return -3;
    for (i = first; i < limit; ++i) {
        uint32_t frame = (uint32_t)i;
        if (bit_set(FREE_BITMAP, frame)) bit_clear(FREE_BITMAP, frame);
    }
    *FREE_COUNT -= remove;
    return 0;
}
static int visit_entry(void *context, const nus_initramfs_newc_entry *entry) {
    (void)context;
    return entry != 0 ? 0 : -1;
}
int nusantara_kernel_native_initramfs_probe(const void *mbi, size_t mbi_bytes) {
    nus_mb2_module module;
    nus_x86_64_bootstrap_direct_map map = { 0u, 0u };
    nus_initramfs_newc_stats stats;
    uintptr_t mapped = (uintptr_t)0u;
    uint64_t length;
    if (mbi == 0 ||
        nus_mb2_find_module(mbi, mbi_bytes, NUS_MB2_SYSTEM_SEED_NAME, &module) != NUS_MB2_MODULE_OK)
        return -1;
    if (module.physical_end <= module.physical_start) return -2;
    length = (uint64_t)module.physical_end - (uint64_t)module.physical_start;
    if (length > (uint64_t)SIZE_MAX) return -3;
    if (nus_x86_64_bootstrap_direct_map_init(&map) != 0) return -4;
    if (reserve_range(module.physical_start, module.physical_end) != 0) return -5;
    if (nus_x86_64_bootstrap_direct_map_resolve_range(
            &map, module.physical_start, length, 1u, &mapped) != 0 || mapped == 0u)
        return -6;
    if (nus_initramfs_newc_walk((const void *)mapped, (size_t)length,
            visit_entry, 0, &stats) != NUS_INITRAMFS_NEWC_OK) return -7;
    return stats.entries != 0u ? 0 : -8;
}
