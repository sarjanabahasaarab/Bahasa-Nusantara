/*
 * Phase 526: freestanding x86_64 native-object contract.
 *
 * This translation unit deliberately contains no boot entry point and does
 * not claim to be the running kernel. It gives the native build pipeline a
 * stable ABI anchor that can be linked with real architecture modules.
 */
#include <stdint.h>
#include "pci-config.h"

#define NUSANTARA_NATIVE_KERNEL_ABI 0x4E55534Bu

uint32_t nusantara_kernel_native_contract(void)
{
    return NUSANTARA_NATIVE_KERNEL_ABI;
}

/* Compile-time ABI checks for the PCI transport consumed by the kernel. */
typedef int (*nus_pci_init_signature)(
    nus_pci_cf8cfc *, const nus_pci_io *, uint8_t, uint8_t);
typedef int (*nus_pci_read_signature)(
    nus_pci_cf8cfc *, uint8_t, uint8_t, uint8_t, uint16_t, uint32_t *);

static nus_pci_init_signature const nus_pci_init_abi_check =
    nus_pci_cf8cfc_init;
static nus_pci_read_signature const nus_pci_read_abi_check =
    nus_pci_cf8cfc_read32;

int nusantara_kernel_pci_abi_contract(void)
{
    return (nus_pci_init_abi_check != 0 && nus_pci_read_abi_check != 0) ? 1 : 0;
}
