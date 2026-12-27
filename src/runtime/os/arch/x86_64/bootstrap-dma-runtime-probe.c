/* SPDX-License-Identifier: Apache-2.0 */
#include "bootstrap-dma-buffer.h"
#include "dma-sync-native.h"
#include <stddef.h>
#include <stdint.h>

#ifndef NUS_X86_BOOTSTRAP_PMM_ALLOCATE_ADDRESS
#error "Bootstrap PMM allocate entry address is required"
#endif
#ifndef NUS_X86_BOOTSTRAP_PMM_RELEASE_ADDRESS
#error "Bootstrap PMM release entry address is required"
#endif

static void serial_text(const char *text) {
    while (*text != '\0') {
        uint32_t budget = 100000u;
        while (budget-- != 0u) {
            uint8_t status;
            __asm__ volatile ("inb %w1, %0" : "=a"(status) : "Nd"((uint16_t)0x3FDu));
            if ((status & 0x20u) != 0u) break;
        }
        __asm__ volatile ("outb %0, %w1" : : "a"((uint8_t)*text++), "Nd"((uint16_t)0x3F8u));
    }
}
static void serial_hex64(uint64_t value) {
    static const char digits[] = "0123456789ABCDEF";
    char out[16];
    unsigned int i;
    for (i = 0u; i < 16u; ++i) { out[15u-i] = digits[value & 0x0Fu]; value >>= 4; }
    for (i = 0u; i < 16u; ++i) {
        uint32_t budget = 100000u;
        while (budget-- != 0u) {
            uint8_t status;
            __asm__ volatile ("inb %w1, %0" : "=a"(status) : "Nd"((uint16_t)0x3FDu));
            if ((status & 0x20u) != 0u) break;
        }
        __asm__ volatile ("outb %0, %w1" : : "a"((uint8_t)out[i]), "Nd"((uint16_t)0x3F8u));
    }
}

typedef struct bootstrap_reserved_range {
    uint32_t start;
    uint32_t end;
} bootstrap_reserved_range;

/* Keep synchronized with X86_BOOTSTRAP_FIXED_RESERVATIONS in the encoder. */
static const bootstrap_reserved_range bootstrap_fixed_reservations[] = {
    {0x00000000u, 0x00200000u}, {0x00200000u, 0x00218000u},
    {0x00218000u, 0x0021C000u}, {0x00220000u, 0x00230000u},
    {0x0024C000u, 0x00250000u}, {0x00251000u, 0x00252000u},
    {0x00260000u, 0x00270000u}, {0x00270000u, 0x00271000u},
    {0x00271000u, 0x00272000u}, {0x00272000u, 0x00273000u},
    {0x00273000u, 0x00276000u}, {0x00276000u, 0x00277000u},
    {0x00277000u, 0x00278000u}, {0x00278000u, 0x00279000u},
    {0x00279000u, 0x0027A000u}, {0x0027A000u, 0x0027B000u},
    {0x002F0000u, 0x002F4000u}, {0x00600000u, 0x00601000u},
    {0x00610000u, 0x00611000u}, {0x00620000u, 0x00621000u},
    {0x00630000u, 0x00631000u}
};

static int bootstrap_frame_is_reserved(uint64_t physical_address) {
    size_t i;
    for (i = 0u; i < sizeof(bootstrap_fixed_reservations) /
                         sizeof(bootstrap_fixed_reservations[0]); ++i) {
        if (physical_address >= bootstrap_fixed_reservations[i].start &&
            physical_address < bootstrap_fixed_reservations[i].end)
            return 1;
    }
    return 0;
}

/* Phase 665: the normalized boot catalog also contains dynamic exclusions. */
static int bootstrap_frame_intersects_catalog(uint64_t physical_address) {
    volatile uint32_t *catalog_count =
        (volatile uint32_t *)(uintptr_t)0x00271000u;
    volatile uint64_t *catalog =
        (volatile uint64_t *)(uintptr_t)0x00271100u;
    uint32_t count = *catalog_count;
    uint32_t i;
    uint64_t frame_end = physical_address + UINT64_C(4096);
    if (count == 0u || count > 160u ||
        frame_end < physical_address) return -1;
    for (i = 0u; i < count; ++i) {
        uint64_t start = catalog[(uint64_t)i * 2u];
        uint64_t end = catalog[(uint64_t)i * 2u + 1u];
        if (start >= end) return -1;
        if (physical_address < end && start < frame_end) return 1;
    }
    return 0;
}

/* Phase 662: BSP-only batch release before AP startup; validate all bits first. */
static uint64_t bootstrap_release_run(uint64_t base, uint64_t count) {
    volatile uint32_t *free_count = (volatile uint32_t *)(uintptr_t)0x00279000u;
    volatile uint32_t *free_map = (volatile uint32_t *)(uintptr_t)0x00279100u;
    volatile uint32_t *owned_map = (volatile uint32_t *)(uintptr_t)0x0027A100u;
    volatile uint32_t *managed_count = (volatile uint32_t *)(uintptr_t)0x00279004u;
    volatile uint32_t *catalog_count = (volatile uint32_t *)(uintptr_t)0x00271000u;
    uint64_t first, i;
    if (count == 0u || (base & UINT64_C(0xFFF)) != 0u ||
        base >= UINT64_C(0x04000000) ||
        count > (UINT64_C(0x04000000) - base) / UINT64_C(4096))
        return 0u;
    if (*managed_count != UINT32_C(0x4000) ||
        *catalog_count == 0u || *catalog_count > 160u ||
        *free_count > *managed_count || count > *managed_count ||
        *free_count > *managed_count - count)
        return 0u;
    first = base / UINT64_C(4096);
    for (i = 0u; i < count; ++i) {
        if (bootstrap_frame_is_reserved(base + i * UINT64_C(4096)) ||
            bootstrap_frame_intersects_catalog(base + i * UINT64_C(4096)) != 0)
            return 0u;
        uint64_t frame = first + i;
        uint32_t mask = UINT32_C(1) << (uint32_t)(frame & 31u);
        uint32_t word = (uint32_t)(frame >> 5);
        /* Both bitmaps use set bits for an unavailable/owned frame:
         * free_map=1 means allocated (0 means free), owned_map=1 means owned.
         * Validate the entire run before clearing either bitmap. */
        if ((owned_map[word] & mask) == 0u || (free_map[word] & mask) == 0u)
            return 0u;
    }
    for (i = 0u; i < count; ++i) {
        uint64_t frame = first + i;
        uint32_t mask = UINT32_C(1) << (uint32_t)(frame & 31u);
        uint32_t word = (uint32_t)(frame >> 5);
        owned_map[word] &= ~mask;
        free_map[word] &= ~mask;
    }
    *free_count += (uint32_t)count;
    return 1u;
}


/* Phase 664: corrupted ownership metadata must never free a fixed reservation. */
static int bootstrap_reserved_release_guard_probe(void) {
    volatile uint32_t *free_count = (volatile uint32_t *)(uintptr_t)0x00279000u;
    volatile uint32_t *free_map = (volatile uint32_t *)(uintptr_t)0x00279100u;
    volatile uint32_t *owned_map = (volatile uint32_t *)(uintptr_t)0x0027A100u;
    const uint32_t frame = UINT32_C(0x00200000) / UINT32_C(4096);
    const uint32_t word = frame >> 5;
    const uint32_t mask = UINT32_C(1) << (frame & 31u);
    uint32_t original_free = free_map[word];
    uint32_t original_owned = owned_map[word];
    uint32_t original_count = *free_count;
    int result;
    /* A fixed page must start reserved (free bit set, ownership clear). */
    if ((original_free & mask) == 0u || (original_owned & mask) != 0u)
        return -1;
    /* Emulate stale/corrupt metadata that falsely marks the reserved page allocated. */
    free_map[word] &= ~mask;
    owned_map[word] |= mask;
    result = bootstrap_release_run(UINT64_C(0x00200000), 1u) == 0u &&
        (free_map[word] & mask) == 0u &&
        (owned_map[word] & mask) != 0u &&
        *free_count == original_count;
    free_map[word] = original_free;
    owned_map[word] = original_owned;
    *free_count = original_count;
    return result ? 0 : -2;
}


/* Phase 665: a dynamic firmware/module exclusion is never batch-released. */
static int bootstrap_dynamic_reserved_release_guard_probe(void) {
    volatile uint32_t *free_count = (volatile uint32_t *)(uintptr_t)0x00279000u;
    volatile uint32_t *free_map = (volatile uint32_t *)(uintptr_t)0x00279100u;
    volatile uint32_t *owned_map = (volatile uint32_t *)(uintptr_t)0x0027A100u;
    volatile uint32_t *catalog_count = (volatile uint32_t *)(uintptr_t)0x00271000u;
    volatile uint64_t *catalog = (volatile uint64_t *)(uintptr_t)0x00271100u;
    uint32_t count = *catalog_count, frame;
    uint32_t selected = UINT32_MAX, word, mask;
    uint64_t old_start, old_end, address;
    uint32_t old_free, old_owned, old_count;
    int result;
    if (count == 0u || count >= 160u || *free_count == 0u)
        return -1;
    /* Find a genuinely free, non-reserved page to temporarily reserve. */
    for (frame = 0u; frame < UINT32_C(0x4000); ++frame) {
        address = (uint64_t)frame * UINT64_C(4096);
        if (bootstrap_frame_is_reserved(address) ||
            bootstrap_frame_intersects_catalog(address) != 0)
            continue;
        word = frame >> 5;
        mask = UINT32_C(1) << (frame & 31u);
        if ((free_map[word] & mask) == 0u &&
            (owned_map[word] & mask) == 0u) {
            selected = frame;
            break;
        }
    }
    if (selected == UINT32_MAX) return -2;
    address = (uint64_t)selected * UINT64_C(4096);
    word = selected >> 5;
    mask = UINT32_C(1) << (selected & 31u);
    old_start = catalog[(uint64_t)count * 2u];
    old_end = catalog[(uint64_t)count * 2u + 1u];
    old_free = free_map[word];
    old_owned = owned_map[word];
    old_count = *free_count;
    catalog[(uint64_t)count * 2u] = address;
    catalog[(uint64_t)count * 2u + 1u] = address + UINT64_C(4096);
    *catalog_count = count + 1u;
    /* Simulate the allocator's allocated state for the newly reserved page. */
    owned_map[word] |= mask;
    --(*free_count);
    result = bootstrap_release_run(address, 1u) == 0u &&
        (free_map[word] & mask) == (old_free & mask) &&
        (owned_map[word] & mask) != 0u &&
        *free_count == old_count - 1u;
    free_map[word] = old_free;
    owned_map[word] = old_owned;
    *free_count = old_count;
    *catalog_count = count;
    catalog[(uint64_t)count * 2u] = old_start;
    catalog[(uint64_t)count * 2u + 1u] = old_end;
    return result ? 0 : -3;
}

int nusantara_kernel_native_bootstrap_dma_probe(void) {
    nus_x86_64_bootstrap_direct_map direct_map = {0u, 0u};
    nus_x86_64_bootstrap_dma_allocator allocator = {0};
    nus_x86_64_bootstrap_pmm_allocate_fn allocate =
        (nus_x86_64_bootstrap_pmm_allocate_fn)(uintptr_t)
            NUS_X86_BOOTSTRAP_PMM_ALLOCATE_ADDRESS;
    nus_x86_64_bootstrap_pmm_release_fn release =
        (nus_x86_64_bootstrap_pmm_release_fn)(uintptr_t)
            NUS_X86_BOOTSTRAP_PMM_RELEASE_ADDRESS;
    nus_dma_constraints constraints = {
        4096u, 4096u, 0u, UINT64_C(0xFFFFFFFF)
    };
    nus_dma_buffer buffer = {0u, (uintptr_t)0u, 0u, 0};
    nus_dma_sync_ops sync_ops = {0, 0};

    serial_text("NUSANTARA_BOOTSTRAP_DMA_PROBE_BEGIN\r\n");
    if (bootstrap_reserved_release_guard_probe() != 0) return -7;
    serial_text("NUSANTARA_BOOTSTRAP_DMA_RESERVED_RELEASE_GUARD_OK\r\n");
    if (bootstrap_dynamic_reserved_release_guard_probe() != 0) return -8;
    serial_text("NUSANTARA_BOOTSTRAP_DMA_DYNAMIC_RESERVED_RELEASE_GUARD_OK\r\n");
    if (nus_x86_64_bootstrap_direct_map_init(&direct_map) != 0)
        return -1;
    if (nus_x86_64_bootstrap_dma_allocator_init(
            &allocator, allocate, release, bootstrap_release_run, &direct_map) != 0)
        return -2;
    if (nus_dma_buffer_acquire(&constraints,
            nus_x86_64_bootstrap_dma_allocate,
            nus_x86_64_bootstrap_dma_release,
            &allocator, &buffer) != 0)
        return -3;
    if (buffer.length != constraints.length ||
        buffer.physical_address == 0u ||
        buffer.virtual_address != (uintptr_t)(
            direct_map.virtual_base + buffer.physical_address)) {
        nus_dma_buffer_release(nus_x86_64_bootstrap_dma_release,
                               &allocator, &buffer);
        return -4;
    }
    serial_text("NUSANTARA_BOOTSTRAP_DMA_PHYSICAL=");
    serial_hex64(buffer.physical_address);
    serial_text("\r\n");
    serial_text("NUSANTARA_BOOTSTRAP_DMA_VIRTUAL=");
    serial_hex64((uint64_t)buffer.virtual_address);
    serial_text("\r\n");
    {
        volatile uint32_t *catalog_count =
            (volatile uint32_t *)(uintptr_t)0x00271000u;
        volatile uint64_t *catalog =
            (volatile uint64_t *)(uintptr_t)0x00271100u;
        uint32_t count = *catalog_count, i;
        uint64_t frame_end = buffer.physical_address + UINT64_C(4096);
        serial_text("NUSANTARA_DMA_RELEASE_FIXED_RESERVED=");
        serial_hex64((uint64_t)bootstrap_frame_is_reserved(buffer.physical_address));
        serial_text("\r\nNUSANTARA_DMA_RELEASE_CATALOG_COUNT=");
        serial_hex64(count);
        serial_text("\r\n");
        for (i = 0u; i < count && i < 160u; ++i) {
            uint64_t start = catalog[(uint64_t)i * 2u];
            uint64_t end = catalog[(uint64_t)i * 2u + 1u];
            if (buffer.physical_address < end && start < frame_end) {
                serial_text("NUSANTARA_DMA_RELEASE_CATALOG_OVERLAP_START=");
                serial_hex64(start);
                serial_text("\r\nNUSANTARA_DMA_RELEASE_CATALOG_OVERLAP_END=");
                serial_hex64(end);
                serial_text("\r\n");
            }
        }
    }

    {
        int init_status = nus_x86_64_dma_sync_ops_init(&sync_ops);
        int device_status = init_status == 0
            ? nus_dma_buffer_sync_for_device(&buffer, 0u, buffer.length,
                NUS_DMA_TO_DEVICE, &sync_ops, 0) : -99;
        int cpu_status = device_status == 0
            ? nus_dma_buffer_sync_for_cpu(&buffer, 0u, buffer.length,
                NUS_DMA_FROM_DEVICE, &sync_ops, 0) : -99;
        serial_text("NUSANTARA_DMA_SYNC_INIT_STATUS=");
        serial_hex64((uint64_t)(int64_t)init_status);
        serial_text("\r\nNUSANTARA_DMA_SYNC_DEVICE_STATUS=");
        serial_hex64((uint64_t)(int64_t)device_status);
        serial_text("\r\nNUSANTARA_DMA_SYNC_CPU_STATUS=");
        serial_hex64((uint64_t)(int64_t)cpu_status);
        serial_text("\r\n");
        if (init_status != 0 || device_status != 0 || cpu_status != 0) {
            (void)nus_dma_buffer_release(nus_x86_64_bootstrap_dma_release,
                                         &allocator, &buffer);
            serial_text("NUSANTARA_DMA_SYNC_FAILED\r\n");
            return -5;
        }
    }

    {
        int release_status = nus_dma_buffer_release(
            nus_x86_64_bootstrap_dma_release, &allocator, &buffer);
        serial_text("NUSANTARA_DMA_BUFFER_RELEASE_STATUS=");
        serial_hex64((uint64_t)(int64_t)release_status);
        serial_text("\r\n");
        if (release_status != 0 ||
            buffer.physical_address != 0u ||
            buffer.virtual_address != (uintptr_t)0u ||
            buffer.length != 0u || allocator.faulted != 0u) {
            serial_text("NUSANTARA_DMA_BUFFER_RELEASE_FAILED\r\n");
            return -6;
        }
    }
    serial_text("NUSANTARA_BOOTSTRAP_DMA_BUFFER_OK\r\n");
    serial_text("NUSANTARA_BOOTSTRAP_DMA_BUFFER_RELEASE_OK\r\n");
    return 0;
}
