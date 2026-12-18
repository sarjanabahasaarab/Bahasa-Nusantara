#ifndef NUSANTARA_X86_64_PCI_CONFIG_H
#define NUSANTARA_X86_64_PCI_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_PCI_CONFIG_ADDRESS_PORT 0x0CF8u
#define NUS_PCI_CONFIG_DATA_PORT    0x0CFCu
#define NUS_PCI_COMMAND_OFFSET      0x0004u
#define NUS_PCI_COMMAND_MEMORY_SPACE 0x0002u
#define NUS_PCI_COMMAND_BUS_MASTER 0x0004u

typedef uint32_t (*nus_pci_in32_fn)(void *context, uint16_t port);
typedef void (*nus_pci_out32_fn)(void *context, uint16_t port, uint32_t value);
typedef void (*nus_pci_lock_fn)(void *context);
typedef uint16_t (*nus_pci_in16_fn)(void *context, uint16_t port);
typedef void (*nus_pci_out16_fn)(void *context, uint16_t port, uint16_t value);

typedef struct nus_pci_io {
    void *context;
    nus_pci_in32_fn in32;
    nus_pci_out32_fn out32;
    /* Both callbacks are mandatory. Concurrent kernel use requires IRQ-safe and SMP-safe serialization. */
    nus_pci_lock_fn lock;
    nus_pci_lock_fn unlock;
} nus_pci_io;

/* Separate extension preserves source compatibility for existing nus_pci_io initializers. */
typedef struct nus_pci_io16 {
    void *context;
    nus_pci_in16_fn in16;
    nus_pci_out16_fn out16;
} nus_pci_io16;

typedef struct nus_pci_bar_info {
    uint64_t physical_base;
    uint8_t assigned;
    uint8_t is_io;
    uint8_t is_64bit;
    uint8_t prefetchable;
} nus_pci_bar_info;

typedef struct nus_pci_cf8cfc {
    nus_pci_io io;
    uint8_t bus_first;
    uint8_t bus_last;
} nus_pci_cf8cfc;

int nus_pci_cf8cfc_init(nus_pci_cf8cfc *pci, const nus_pci_io *io,
                        uint8_t bus_first, uint8_t bus_last);
int nus_pci_cf8cfc_read32(nus_pci_cf8cfc *pci, uint8_t bus,
                          uint8_t device, uint8_t function,
                          uint16_t offset, uint32_t *value);

/* Read and decode one firmware-programmed BAR without probing or writing it.
 * header_type must be 0 (endpoint) or 1 (PCI-to-PCI bridge). BAR size is
 * deliberately not guessed; this API never performs destructive sizing writes.
 * A 64-bit BAR consumes the following BAR slot. */
int nus_pci_cf8cfc_read_bar(nus_pci_cf8cfc *pci, uint8_t bus,
                            uint8_t device, uint8_t function,
                            uint8_t header_type, uint8_t bar_index,
                            nus_pci_bar_info *info);

/*
 * Enable only PCI Command.Memory Space Enable using a 16-bit config write.
 * The callback form is testable and never enables Bus Mastering.
 */
int nus_pci_cf8cfc_enable_memory_space(nus_pci_cf8cfc *pci,
                                       const nus_pci_io16 *io16,
                                       uint8_t bus, uint8_t device,
                                       uint8_t function);

/*
 * Disable PCI Bus Mastering and verify the command-register readback.
 * This is the hardware-facing first step of quiescence; it does not prove
 * outstanding DMA has drained or that reset/interrupt synchronization ran.
 */
int nus_pci_cf8cfc_disable_bus_master(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function);

/*
 * Explicit evidence that the caller has completed the prerequisites for DMA.
 * This is a caller assertion, not hardware discovery; every field must be 1.
 */
typedef struct nus_pci_dma_ready {
    uint8_t device_identified;
    uint8_t memory_bar_mapped;
    uint8_t dma_buffers_ready;
    uint8_t queues_configured;
} nus_pci_dma_ready;

/*
 * Enable PCI Bus Mastering only after all DMA prerequisites are asserted.
 * Memory Space Enable must already be set. The 16-bit callback readback
 * verifies the command register after the write.
 */
int nus_pci_cf8cfc_enable_bus_master(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_pci_dma_ready *ready);

/*
 * Native x86_64 variant. Performs privileged port I/O and must only be called
 * by the kernel in Ring 0 after PCI function identity/resource checks.
 * The PCI transport's lock must serialize all CF8/CFC users safely.
 */
int nus_pci_cf8cfc_enable_bus_master_native(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    const nus_pci_dma_ready *ready);

int nus_pci_cf8cfc_enable_memory_space_native(nus_pci_cf8cfc *pci,
                                               uint8_t bus, uint8_t device,
                                               uint8_t function);

/* Privileged x86_64 port-I/O primitives. Calling outside ring 0 may fault. */
uint16_t nus_x86_64_in16(uint16_t port);
void nus_x86_64_out16(uint16_t port, uint16_t value);
uint32_t nus_x86_64_in32(uint16_t port);
void nus_x86_64_out32(uint16_t port, uint32_t value);

#ifdef __cplusplus
}
#endif
#endif
