/* SPDX-License-Identifier: Apache-2.0 */
#include "initramfs-native-boot.h"
#include "x86-bootstrap-direct-map.h"
#include "../../components/09-multiboot2-module.h"
#include "../../components/09-initramfs-rofs.h"
#include "../../components/09-system-seed-contract.h"
#include "../../components/09-pmm-range-reservation.h"
#include <stdint.h>
#define FREE_COUNT ((volatile uint32_t *)(uintptr_t)0x00279000u)
#define FREE_BITMAP ((volatile uint8_t *)(uintptr_t)0x00279100u)
#define ALLOC_BITMAP ((volatile const uint8_t *)(uintptr_t)0x0027a100u)
#define FRAME_COUNT 0x4000u
#define PAGE_SIZE 0x1000u
int nusantara_kernel_native_initramfs_probe(const void *mbi, size_t mbi_bytes) {
    nus_mb2_module module;
    nus_x86_64_bootstrap_direct_map map = { 0u, 0u };
    nus_pmm_range_reservation_state reservation = {
        FREE_BITMAP, ALLOC_BITMAP, FREE_COUNT, FRAME_COUNT, 0x0800u
    };
    uintptr_t mapped = (uintptr_t)0u;
    uint64_t length;
    if (mbi == 0 ||
        nus_mb2_find_module(mbi, mbi_bytes, NUS_MB2_SYSTEM_SEED_NAME, &module) != NUS_MB2_MODULE_OK)
        return -1;
    if (module.physical_end <= module.physical_start) return -2;
    length = (uint64_t)module.physical_end - (uint64_t)module.physical_start;
    if (length > (uint64_t)SIZE_MAX) return -3;
    if (nus_x86_64_bootstrap_direct_map_init(&map) != 0) return -4;

    /* Reserve the complete module before resolving or dereferencing its bytes. */
    if (nus_pmm_reserve_physical_range(&reservation, module.physical_start,
            module.physical_end, PAGE_SIZE) != NUS_PMM_RANGE_OK)
        return -5;
    if (nus_x86_64_bootstrap_direct_map_resolve_range(
            &map, module.physical_start, length, 1u, &mapped) != 0 || mapped == 0u)
        return -6;
    if (nus_initramfs_rofs_mount((const void *)mapped, (size_t)length) !=
            NUS_INITRAMFS_ROFS_OK) return -7;
    if (!nus_initramfs_rofs_is_mounted() ||
            nus_initramfs_rofs_entry_count() == 0u) return -8;
    {
        nus_system_seed_result seed_result = nus_system_seed_validate();
        if (seed_result != NUS_SYSTEM_SEED_OK) return -100 - (int)seed_result;
    }
    return 0;
}
