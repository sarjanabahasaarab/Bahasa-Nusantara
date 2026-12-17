#include "pci-config.h"

static int valid_location(const nus_pci_cf8cfc *pci, uint8_t bus,
                          uint8_t device, uint8_t function, uint16_t offset) {
    if (pci == 0 || bus < pci->bus_first || bus > pci->bus_last) return 0;
    if (device > 31u || function > 7u) return 0;
    if (offset > 252u || (offset & 3u) != 0u) return 0;
    return 1;
}

static uint32_t config_address(uint8_t bus, uint8_t device,
                               uint8_t function, uint16_t offset) {
    return 0x80000000u |
           ((uint32_t)bus << 16) |
           ((uint32_t)device << 11) |
           ((uint32_t)function << 8) |
           ((uint32_t)offset & 0xFCu);
}

int nus_pci_cf8cfc_init(nus_pci_cf8cfc *pci, const nus_pci_io *io,
                        uint8_t bus_first, uint8_t bus_last) {
    if (pci == 0 || io == 0 || io->in32 == 0 || io->out32 == 0) return -1;
    if (io->lock == 0 || io->unlock == 0) return -2;
    if (bus_first > bus_last) return -3;
    pci->io = *io;
    pci->bus_first = bus_first;
    pci->bus_last = bus_last;
    return 0;
}

int nus_pci_cf8cfc_read32(nus_pci_cf8cfc *pci, uint8_t bus,
                          uint8_t device, uint8_t function,
                          uint16_t offset, uint32_t *value) {
    if (value == 0 || !valid_location(pci, bus, device, function, offset)) return -1;

    pci->io.lock(pci->io.context);
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, offset));
    *value = pci->io.in32(pci->io.context, NUS_PCI_CONFIG_DATA_PORT);
    pci->io.unlock(pci->io.context);
    return 0;
}

int nus_pci_cf8cfc_enable_memory_space(nus_pci_cf8cfc *pci,
                                       const nus_pci_io16 *io16,
                                       uint8_t bus, uint8_t device,
                                       uint8_t function) {
    uint16_t command;
    if (!valid_location(pci, bus, device, function, NUS_PCI_COMMAND_OFFSET))
        return -1;
    if (io16 == 0 || io16->in16 == 0 || io16->out16 == 0)
        return -2;

    pci->io.lock(pci->io.context);
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, NUS_PCI_COMMAND_OFFSET));
    command = io16->in16(io16->context, NUS_PCI_CONFIG_DATA_PORT);
    command = (uint16_t)(command | NUS_PCI_COMMAND_MEMORY_SPACE);
    io16->out16(io16->context, NUS_PCI_CONFIG_DATA_PORT, command);
    pci->io.unlock(pci->io.context);
    return 0;
}

static uint16_t native_in16(void *context, uint16_t port) {
    (void)context;
    return nus_x86_64_in16(port);
}

static void native_out16(void *context, uint16_t port, uint16_t value) {
    (void)context;
    nus_x86_64_out16(port, value);
}

int nus_pci_cf8cfc_enable_memory_space_native(nus_pci_cf8cfc *pci,
                                               uint8_t bus, uint8_t device,
                                               uint8_t function) {
    const nus_pci_io16 native_io16 = { 0, native_in16, native_out16 };
    return nus_pci_cf8cfc_enable_memory_space(pci, &native_io16,
                                               bus, device, function);
}

#if defined(__x86_64__)
uint16_t nus_x86_64_in16(uint16_t port) {
    uint16_t value;
    __asm__ volatile ("inw %w1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
void nus_x86_64_out16(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %w1" : : "a"(value), "Nd"(port));
}
uint32_t nus_x86_64_in32(uint16_t port) {
    uint32_t value;
    __asm__ volatile ("inl %w1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
void nus_x86_64_out32(uint16_t port, uint32_t value) {
    __asm__ volatile ("outl %0, %w1" : : "a"(value), "Nd"(port));
}
#else
#error "NUSANTARA x86_64 PCI port-I/O requires an x86_64 compiler target"
#endif
