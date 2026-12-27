#ifndef NUSANTARA_X86_64_PCI_CONFIG_H
#define NUSANTARA_X86_64_PCI_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_PCI_CONFIG_ADDRESS_PORT 0x0CF8u
#define NUS_PCI_CONFIG_DATA_PORT    0x0CFCu
#define NUS_PCI_COMMAND_OFFSET      0x0004u
#define NUS_PCI_COMMAND_IO_SPACE    0x0001u
#define NUS_PCI_COMMAND_MEMORY_SPACE 0x0002u
#define NUS_PCI_COMMAND_BUS_MASTER 0x0004u
#define NUS_PCI_CONFIG_BAR_COUNT 6u
#define NUS_PCI_FLR_DEVICE_CONTROL_BIT 0x8000u
#define NUS_PCI_FLR_MINIMUM_DELAY_US 100000u

typedef uint32_t (*nus_pci_in32_fn)(void *context, uint16_t port);
typedef void (*nus_pci_out32_fn)(void *context, uint16_t port, uint32_t value);
typedef void (*nus_pci_lock_fn)(void *context);
typedef uint16_t (*nus_pci_in16_fn)(void *context, uint16_t port);
typedef void (*nus_pci_out16_fn)(void *context, uint16_t port, uint16_t value);
typedef void (*nus_pci_delay_us_fn)(void *context, uint32_t delay_us);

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


/* Read-only result of scanning the conventional PCI capability list. */
typedef struct nus_pci_pcie_flr_info {
    uint8_t pcie_capability_found;
    uint8_t pcie_capability_offset;
    uint8_t flr_supported;
} nus_pci_pcie_flr_info;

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

/*
 * Safely discover implemented BAR sizes for an unclaimed/quiesced function.
 * The routine temporarily clears PCI I/O Space Enable, Memory Space Enable,
 * and Bus Master, probes BAR masks, restores every BAR, restores the original
 * I/O and Memory Space Enable states, and deliberately leaves Bus Master
 * disabled. It does not
 * assign BAR addresses, map MMIO, or prove that outstanding device requests
 * have drained; the caller must quiesce the function before invoking it.
 *
 * sizes[i] is zero for an unimplemented BAR and for the upper dword of a
 * 64-bit BAR. Header type 0 exposes six BAR slots; type 1 exposes two.
 * Returns 0 on success, -1 invalid arguments, -2 missing 16-bit I/O,
 * -3 unsupported header type, -4 command bits could not be disabled,
 * -5 malformed/unsupported BAR layout or mask, -6 BAR restoration mismatch,
 * -7 BAR size/alignment invalid, or -8 command-register restoration failure.
 */
int nus_pci_cf8cfc_probe_bar_sizes(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function, uint8_t header_type,
    uint64_t sizes[NUS_PCI_CONFIG_BAR_COUNT]);


/* Read and decode one firmware-programmed BAR without probing or writing it.
 * header_type must be 0 (endpoint) or 1 (PCI-to-PCI bridge). BAR size is
 * deliberately not guessed; this API never performs destructive sizing writes.
 * A 64-bit BAR consumes the following BAR slot. Returns -9 for an I/O BAR
 * with reserved bit 1 set; output fields are cleared on every decode error. */
int nus_pci_cf8cfc_read_bar(nus_pci_cf8cfc *pci, uint8_t bus,
                            uint8_t device, uint8_t function,
                            uint8_t header_type, uint8_t bar_index,
                            nus_pci_bar_info *info);

/* Enable only PCI Command.Memory Space Enable using a 16-bit config write.
 * The callback form is testable and never enables Bus Mastering. */
int nus_pci_cf8cfc_enable_memory_space(nus_pci_cf8cfc *pci,
                                       const nus_pci_io16 *io16,
                                       uint8_t bus, uint8_t device,
                                       uint8_t function);

/* Disable PCI Bus Mastering and verify the command-register readback.
 * This does not prove outstanding DMA has drained or reset/interrupt
 * synchronization has run. */
int nus_pci_cf8cfc_disable_bus_master(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function);

/*
 * Scan the conventional capability list and report PCI Express FLR support.
 * Returns 0 for a valid scan (including no PCIe capability), -1 for invalid
 * arguments/location, or -2 for a malformed/cyclic capability list.
 * This function only reads configuration space; it never initiates an FLR.
 */
int nus_pci_cf8cfc_discover_flr(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    nus_pci_pcie_flr_info *info);

/* Caller-supplied quiescence evidence. These are assertions from the device
 * driver/interrupt subsystem, not facts independently proven by PCI config. */
typedef struct nus_pci_flr_quiesce {
    uint8_t driver_quiesced;
    uint8_t dma_requests_retired;
    uint8_t interrupts_masked;
    uint8_t interrupts_synchronized;
} nus_pci_flr_quiesce;

/*
 * Initiate PCIe FLR only when the driver has quiesced, DMA requests are retired,
 * interrupts are masked and synchronized, and PCI Command.Bus Master is
 * observed clear. delay_us must provide a monotonic wait of at least 100000 us.
 *
 * Return 0 means the FLR request was issued and the mandatory post-FLR quiet
 * interval elapsed. It does NOT prove the device has been re-enumerated,
 * reinitialized, or is ready for DMA. Never free/reuse DMA memory based only
 * on this return value.
 * Returns -1 invalid arguments/location, -2 missing quiescence evidence,
 * -3 Bus Master still enabled, -4 FLR absent/unsupported, -5 config write
 * precondition/capability mismatch.
 */
int nus_pci_cf8cfc_initiate_flr(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_pci_flr_quiesce *quiesce,
    nus_pci_delay_us_fn delay_us, void *delay_context);

/* Read-only snapshot captured after FLR. This is identity/configuration evidence,
 * not proof that the device's internal datapath or DMA engine is operational. */
typedef struct nus_pci_post_flr_snapshot {
    uint16_t vendor_id;
    uint16_t device_id;
    uint16_t command;
    uint8_t revision_id;
    uint8_t class_code;
    uint8_t subclass;
    uint8_t programming_interface;
    uint8_t header_type;
} nus_pci_post_flr_snapshot;

/* Verify that the same PCI function is present after the FLR quiet interval.
 * The expected IDs prevent accidentally accepting a different function at the
 * same BDF. Bus Master must still be disabled. No BAR writes, DMA, or interrupts
 * are performed. Returns -1 invalid input, -2 absent function, -3 identity
 * mismatch, or -4 Bus Master unexpectedly enabled. */
int nus_pci_cf8cfc_verify_post_flr(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    uint16_t expected_vendor_id, uint16_t expected_device_id,
    nus_pci_post_flr_snapshot *snapshot);

/* Explicit evidence that the caller has completed the prerequisites for DMA.
 * This is a caller assertion, not hardware discovery; every field must be 1. */
typedef struct nus_pci_dma_ready {
    uint8_t device_identified;
    uint8_t memory_bar_mapped;
    uint8_t dma_buffers_ready;
    uint8_t queues_configured;
} nus_pci_dma_ready;

/* Enable PCI Bus Mastering only after all DMA prerequisites are asserted.
 * Memory Space Enable must already be set. The 16-bit callback readback
 * verifies the command register after the write. */
int nus_pci_cf8cfc_enable_bus_master(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_pci_dma_ready *ready);

/* Native x86_64 variant. Performs privileged port I/O and must only be called
 * by the kernel in Ring 0 after PCI function identity/resource checks.
 * The PCI transport's lock must serialize all CF8/CFC users safely. */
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
