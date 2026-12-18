/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-pci-common.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_common {
    uint64_t registers[28];
    uint32_t writes;
    uint32_t fail_offset;
} fake_common;

static int fake_read(void *context, uint32_t offset, uint8_t width,
                     uint64_t *value) {
    fake_common *fake = (fake_common *)context;
    if (fake == NULL || value == NULL ||
        (width != 2u && width != 8u) ||
        (offset & (uint32_t)(width - 1u)) != 0u ||
        offset > 56u || (uint32_t)width > 56u - offset) return -1;
    *value = fake->registers[offset / 2u];
    return 0;
}

static int fake_write(void *context, uint32_t offset, uint8_t width,
                      uint64_t value) {
    fake_common *fake = (fake_common *)context;
    if (fake == NULL || (width != 2u && width != 8u) ||
        offset + width > 56u || (offset & (uint32_t)(width - 1u)) != 0u)
        return -1;
    if (fake->fail_offset == offset) return -1;
    fake->registers[offset / 2u] = value;
    ++fake->writes;
    return 0;
}

int main(void) {
    fake_common fake;
    nus_virtio_pci_common_io io;
    nus_virtio_pci_queue_config result;

    memset(&fake, 0, sizeof(fake));
    memset(&io, 0, sizeof(io));
    io.length = 56u;
    io.read = fake_read;
    io.write = fake_write;
    io.context = &fake;

    fake.registers[24u / 2u] = 128u;
    fake.registers[28u / 2u] = 0u;
    fake.registers[30u / 2u] = 7u;

    assert(nus_virtio_pci_configure_queue(&io, 0u, 64u,
        UINT64_C(0x100000), UINT64_C(0x101000), UINT64_C(0x102000),
        &result) == 0);
    assert(result.queue_size == 64u);
    assert(result.notify_offset == 7u);
    assert(fake.registers[28u / 2u] == 1u);
    assert(fake.registers[32u / 2u] == UINT64_C(0x100000));
    assert(fake.registers[40u / 2u] == UINT64_C(0x101000));
    assert(fake.registers[48u / 2u] == UINT64_C(0x102000));

    memset(&fake, 0, sizeof(fake));
    fake.registers[24u / 2u] = 32u;
    assert(nus_virtio_pci_configure_queue(&io, 0u, 64u,
        UINT64_C(0x100000), UINT64_C(0x101000), UINT64_C(0x102000),
        &result) == -7);

    memset(&fake, 0, sizeof(fake));
    fake.registers[24u / 2u] = 64u;
    fake.fail_offset = 40u;
    assert(nus_virtio_pci_configure_queue(&io, 0u, 32u,
        UINT64_C(0x100000), UINT64_C(0x101000), UINT64_C(0x102000),
        &result) == -9);
    assert(fake.registers[28u / 2u] == 0u);

    assert(nus_virtio_pci_configure_queue(&io, 0u, 0u,
        UINT64_C(0x100000), UINT64_C(0x101000), UINT64_C(0x102000),
        &result) == -3);
    assert(nus_virtio_pci_configure_queue(&io, 0u, 3u,
        UINT64_C(0x100000), UINT64_C(0x101000), UINT64_C(0x102000),
        &result) == -3);
    assert(nus_virtio_pci_configure_queue(&io, 0u, 8u,
        UINT64_C(0x100001), UINT64_C(0x101000), UINT64_C(0x102000),
        &result) == -4);

    puts("[LULUS] Phase 536 VirtIO PCI common queue configuration");
    return 0;
}
