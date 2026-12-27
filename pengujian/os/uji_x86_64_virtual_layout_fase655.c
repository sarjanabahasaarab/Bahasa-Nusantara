#include "../../src/runtime/os/arch/x86_64/x86-64-virtual-layout.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static unsigned int pml4_slot(uint64_t address) {
    return (unsigned int)((address >> 39) & UINT64_C(0x1FF));
}
static int canonical_48(uint64_t address) {
    uint64_t upper = address >> 48;
    uint64_t sign = (address >> 47) & 1u;
    return sign != 0u ? upper == UINT64_C(0xFFFF) : upper == 0u;
}
static int same_pml4_slot(uint64_t base, uint64_t size) {
    if (size == 0u || size - 1u > UINT64_MAX - base) return 0;
    return pml4_slot(base) == pml4_slot(base + size - 1u);
}
int main(void) {
    assert(NUS_X86_64_VA_PML4_SLOT_SIZE == UINT64_C(0x8000000000));
    assert(canonical_48(NUS_X86_64_VA_DIRECT_MAP_BASE));
    assert(canonical_48(NUS_X86_64_VA_KERNEL_HEAP_BASE));
    assert(canonical_48(NUS_X86_64_VA_PCI_MMIO_BASE));
    assert(canonical_48(NUS_X86_64_VA_KERNEL_STACK_BASE));
    assert(canonical_48(NUS_X86_64_VA_KERNEL_IMAGE_BASE));
    assert(pml4_slot(NUS_X86_64_VA_DIRECT_MAP_BASE) == 256u);
    assert(pml4_slot(NUS_X86_64_VA_KERNEL_HEAP_BASE) == 288u);
    assert(pml4_slot(NUS_X86_64_VA_PCI_MMIO_BASE) == 320u);
    assert(pml4_slot(NUS_X86_64_VA_KERNEL_STACK_BASE) == 352u);
    assert(pml4_slot(NUS_X86_64_VA_KERNEL_IMAGE_BASE) == 511u);
    assert(same_pml4_slot(NUS_X86_64_VA_PCI_MMIO_BASE,
                          NUS_X86_64_VA_PCI_MMIO_SIZE));
    assert(same_pml4_slot(NUS_X86_64_VA_KERNEL_STACK_BASE,
                          NUS_X86_64_VA_KERNEL_STACK_SIZE));
    assert(NUS_X86_64_VA_PCI_MMIO_BASE != NUS_X86_64_VA_DIRECT_MAP_BASE);
    assert(NUS_X86_64_VA_KERNEL_STACK_BASE != NUS_X86_64_VA_DIRECT_MAP_BASE);
    assert(NUS_X86_64_VA_KERNEL_STACK_BASE != NUS_X86_64_VA_PCI_MMIO_BASE);
    puts("[LULUS] Phase 655 x86_64 higher-half virtual address ownership");
    return 0;
}
