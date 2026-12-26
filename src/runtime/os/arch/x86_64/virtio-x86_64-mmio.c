#include "virtio-x86_64-mmio.h"

#include <stddef.h>
#include <stdint.h>

#if !defined(__x86_64__)
#error "virtio-x86_64-mmio.c must only be built for x86_64"
#endif

int nus_virtio_x86_64_mmio_write16(
    void *context, volatile uint8_t *mapped_base,
    uint32_t offset, uint16_t value) {
    uintptr_t address;

    (void)context;
    if (mapped_base == NULL || (offset & 1u) != 0u)
        return -1;

    if ((uintptr_t)mapped_base > UINTPTR_MAX - (uintptr_t)offset)
        return -2;
    address = (uintptr_t)mapped_base + (uintptr_t)offset;
    if ((address & (uintptr_t)1u) != 0u)
        return -3;

    /*
     * The caller's range-checked notify adapter guarantees that two bytes
     * remain inside the mapped capability. Volatile preserves the device
     * access; the compiler barrier prevents reordering across this store.
     */
    __asm__ __volatile__("" ::: "memory");
    *(volatile uint16_t *)address = value;
    return 0;
}

int nus_virtio_x86_64_mmio_write_barrier(void *context) {
    (void)context;
    /*
     * VirtIO queue/ring stores must become visible before the MMIO doorbell.
     * SFENCE orders prior stores on x86_64; the memory clobber also constrains
     * compiler reordering. This is not a DMA mapping or cache-maintenance API.
     */
    __asm__ __volatile__("sfence" ::: "memory");
    return 0;
}
