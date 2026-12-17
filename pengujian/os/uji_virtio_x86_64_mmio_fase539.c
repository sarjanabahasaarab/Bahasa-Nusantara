#include "../../src/runtime/os/arch/x86_64/virtio-x86_64-mmio.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    _Alignas(8) volatile uint8_t registers[16] = {0};

    assert(nus_virtio_x86_64_mmio_write16(NULL, registers, 2u, 0x1234u) == 0);
    assert(*(volatile uint16_t *)(registers + 2u) == 0x1234u);

    assert(nus_virtio_x86_64_mmio_write16(NULL, NULL, 0u, 1u) == -1);
    assert(nus_virtio_x86_64_mmio_write16(NULL, registers, 1u, 1u) == -1);
    assert(nus_virtio_x86_64_mmio_write16(NULL, registers + 1u, 0u, 1u) == -3);
    assert(nus_virtio_x86_64_mmio_write_barrier(NULL) == 0);

    puts("Phase 539 x86_64 MMIO primitive tests: PASS");
    return 0;
}
