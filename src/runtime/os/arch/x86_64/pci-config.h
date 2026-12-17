#ifndef NUSANTARA_X86_64_PCI_CONFIG_H
#define NUSANTARA_X86_64_PCI_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_PCI_CONFIG_ADDRESS_PORT 0x0CF8u
#define NUS_PCI_CONFIG_DATA_PORT    0x0CFCu

typedef uint32_t (*nus_pci_in32_fn)(void *context, uint16_t port);
typedef void (*nus_pci_out32_fn)(void *context, uint16_t port, uint32_t value);
typedef void (*nus_pci_lock_fn)(void *context);

typedef struct nus_pci_io {
    void *context;
    nus_pci_in32_fn in32;
    nus_pci_out32_fn out32;
    /* Both callbacks are mandatory. Concurrent kernel use requires IRQ-safe and SMP-safe serialization. */
    nus_pci_lock_fn lock;
    nus_pci_lock_fn unlock;
} nus_pci_io;

typedef struct nus_pci_cf8cfc {
    nus_pci_io io;
    uint8_t bus_first;
    uint8_t bus_last;
} nus_pci_cf8cfc;

/*
 * Read-only PCI Configuration Mechanism #1 transport.
 * Caller must provide ring-0 port-I/O callbacks and appropriate locking.
 */
int nus_pci_cf8cfc_init(nus_pci_cf8cfc *pci, const nus_pci_io *io,
                        uint8_t bus_first, uint8_t bus_last);
int nus_pci_cf8cfc_read32(nus_pci_cf8cfc *pci, uint8_t bus,
                          uint8_t device, uint8_t function,
                          uint16_t offset, uint32_t *value);

/* Privileged x86_64 port-I/O primitives. Calling outside ring 0 may fault. */
uint32_t nus_x86_64_in32(uint16_t port);
void nus_x86_64_out32(uint16_t port, uint32_t value);

#ifdef __cplusplus
}
#endif
#endif
