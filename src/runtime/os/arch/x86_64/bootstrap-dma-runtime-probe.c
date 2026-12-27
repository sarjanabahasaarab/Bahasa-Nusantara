/* SPDX-License-Identifier: Apache-2.0 */
#include "bootstrap-dma-buffer.h"
#include "dma-sync-native.h"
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

/* Phase 662: BSP-only batch release before AP startup; validate all bits first. */
static uint64_t bootstrap_release_run(uint64_t base, uint64_t count) {
    volatile uint32_t *free_count = (volatile uint32_t *)(uintptr_t)0x00279000u;
    volatile uint32_t *free_map = (volatile uint32_t *)(uintptr_t)0x00279100u;
    volatile uint32_t *owned_map = (volatile uint32_t *)(uintptr_t)0x0027A100u;
    uint64_t first, i;
    if (count == 0u || (base & UINT64_C(0xFFF)) != 0u ||
        base >= UINT64_C(0x04000000) ||
        count > (UINT64_C(0x04000000) - base) / UINT64_C(4096))
        return 0u;
    first = base / UINT64_C(4096);
    for (i = 0u; i < count; ++i) {
        uint64_t frame = first + i;
        uint32_t mask = UINT32_C(1) << (uint32_t)(frame & 31u);
        uint32_t word = (uint32_t)(frame >> 5);
        if ((owned_map[word] & mask) == 0u || (free_map[word] & mask) != 0u)
            return 0u;
    }
    for (i = 0u; i < count; ++i) {
        uint64_t frame = first + i;
        uint32_t mask = UINT32_C(1) << (uint32_t)(frame & 31u);
        uint32_t word = (uint32_t)(frame >> 5);
        owned_map[word] &= ~mask;
        free_map[word] |= mask;
    }
    *free_count += (uint32_t)count;
    return 1u;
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

    if (nus_x86_64_dma_sync_ops_init(&sync_ops) != 0 ||
        nus_dma_buffer_sync_for_device(&buffer, 0u, buffer.length,
            NUS_DMA_TO_DEVICE, &sync_ops, 0) != 0 ||
        nus_dma_buffer_sync_for_cpu(&buffer, 0u, buffer.length,
            NUS_DMA_FROM_DEVICE, &sync_ops, 0) != 0) {
        nus_dma_buffer_release(nus_x86_64_bootstrap_dma_release,
                               &allocator, &buffer);
        return -5;
    }

    nus_dma_buffer_release(nus_x86_64_bootstrap_dma_release,
                           &allocator, &buffer);
    if (buffer.physical_address != 0u ||
        buffer.virtual_address != (uintptr_t)0u ||
        buffer.length != 0u || allocator.faulted != 0u)
        return -6;
    serial_text("NUSANTARA_BOOTSTRAP_DMA_BUFFER_OK\r\n");
    serial_text("NUSANTARA_BOOTSTRAP_DMA_BUFFER_RELEASE_OK\r\n");
    return 0;
}
