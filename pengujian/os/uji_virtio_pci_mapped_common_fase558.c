#include "../../src/runtime/os/arch/x86_64/virtio-pci-mapped-common.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Alignas(8) static volatile uint8_t common_bytes[56];
#else
static volatile uint64_t common_storage[7];
#define common_bytes ((volatile uint8_t *)common_storage)
#endif

int main(void) {
    nus_virtio_mmio_region region;
    nus_virtio_pci_common_io common;
    nus_virtio_pci_queue_config queue;
    uint64_t value = 0u;

    memset((void *)common_bytes, 0, sizeof(common_bytes));
    region.physical_address = 0x100000u;
    region.length = (uint32_t)sizeof(common_bytes);
    region.virtual_address = common_bytes;

    assert(nus_virtio_pci_common_bind_mapped(&region, &common) == 0);
    *(volatile uint16_t *)(void *)(common_bytes + 24u) = 128u;
    *(volatile uint16_t *)(void *)(common_bytes + 28u) = 0u;
    *(volatile uint16_t *)(void *)(common_bytes + 30u) = 9u;

    assert(common.read(common.context, 24u, 2u, &value) == 0);
    assert(value == 128u);
    assert(nus_virtio_pci_configure_queue(
        &common, 0u, 64u, UINT64_C(0x100000),
        UINT64_C(0x101000), UINT64_C(0x102000), &queue) == 0);
    assert(queue.queue_size == 64u);
    assert(queue.notify_offset == 9u);
    assert(*(volatile uint16_t *)(void *)(common_bytes + 28u) == 1u);
    assert(*(volatile uint64_t *)(void *)(common_bytes + 32u) ==
           UINT64_C(0x100000));
    assert(*(volatile uint64_t *)(void *)(common_bytes + 40u) ==
           UINT64_C(0x101000));
    assert(*(volatile uint64_t *)(void *)(common_bytes + 48u) ==
           UINT64_C(0x102000));

    assert(common.read(common.context, 56u, 1u, &value) != 0);
    assert(common.read(common.context, 22u, 4u, &value) != 0);
    assert(common.write(common.context, 24u, 2u, UINT64_C(0x10000)) != 0);

    region.length = 55u;
    assert(nus_virtio_pci_common_bind_mapped(&region, &common) == -2);
    assert(common.read == NULL && common.write == NULL);

    puts("Phase 558 mapped VirtIO PCI common_cfg: PASS");
    return 0;
}
