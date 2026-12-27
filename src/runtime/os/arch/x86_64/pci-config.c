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

static void read32_locked(nus_pci_cf8cfc *pci, uint8_t bus,
                           uint8_t device, uint8_t function,
                           uint16_t offset, uint32_t *value) {
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, offset));
    *value = pci->io.in32(pci->io.context, NUS_PCI_CONFIG_DATA_PORT);
}

int nus_pci_cf8cfc_read32(nus_pci_cf8cfc *pci, uint8_t bus,
                          uint8_t device, uint8_t function,
                          uint16_t offset, uint32_t *value) {
    if (value == 0 || !valid_location(pci, bus, device, function, offset)) return -1;

    pci->io.lock(pci->io.context);
    read32_locked(pci, bus, device, function, offset, value);
    pci->io.unlock(pci->io.context);
    return 0;
}


static void write32_locked(nus_pci_cf8cfc *pci, uint8_t bus,
                           uint8_t device, uint8_t function,
                           uint16_t offset, uint32_t value) {
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, offset));
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_DATA_PORT, value);
}

static uint16_t read16_locked(nus_pci_cf8cfc *pci,
                              const nus_pci_io16 *io16,
                              uint8_t bus, uint8_t device,
                              uint8_t function, uint16_t offset) {
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, offset));
    return io16->in16(io16->context, NUS_PCI_CONFIG_DATA_PORT);
}

static void write16_locked(nus_pci_cf8cfc *pci,
                           const nus_pci_io16 *io16,
                           uint8_t bus, uint8_t device,
                           uint8_t function, uint16_t offset,
                           uint16_t value) {
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, offset));
    io16->out16(io16->context, NUS_PCI_CONFIG_DATA_PORT, value);
}

int nus_pci_cf8cfc_probe_bar_sizes(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function, uint8_t header_type,
    uint64_t sizes[NUS_PCI_CONFIG_BAR_COUNT]) {
    uint16_t original_command;
    uint16_t disabled_command;
    uint16_t verified_command;
    uint8_t bar_count;
    uint8_t i;
    int result = 0;

    if (sizes != 0) {
        for (i = 0u; i < NUS_PCI_CONFIG_BAR_COUNT; ++i) sizes[i] = 0u;
    }
    if (sizes == 0 ||
        !valid_location(pci, bus, device, function, NUS_PCI_COMMAND_OFFSET) ||
        !valid_location(pci, bus, device, function, 0x10u))
        return -1;
    if (io16 == 0 || io16->in16 == 0 || io16->out16 == 0) return -2;

    header_type = (uint8_t)(header_type & 0x7Fu);
    if (header_type == 0u) bar_count = 6u;
    else if (header_type == 1u) bar_count = 2u;
    else return -3;

    pci->io.lock(pci->io.context);
    original_command = read16_locked(
        pci, io16, bus, device, function, NUS_PCI_COMMAND_OFFSET);
    disabled_command = (uint16_t)(original_command &
        (uint16_t)~(NUS_PCI_COMMAND_IO_SPACE |
                    NUS_PCI_COMMAND_MEMORY_SPACE |
                    NUS_PCI_COMMAND_BUS_MASTER));
    write16_locked(pci, io16, bus, device, function,
                   NUS_PCI_COMMAND_OFFSET, disabled_command);
    verified_command = read16_locked(
        pci, io16, bus, device, function, NUS_PCI_COMMAND_OFFSET);
    if ((verified_command & (NUS_PCI_COMMAND_IO_SPACE |
                             NUS_PCI_COMMAND_MEMORY_SPACE |
                             NUS_PCI_COMMAND_BUS_MASTER)) != 0u) {
        result = -4;
        goto restore_command;
    }

    for (i = 0u; i < bar_count; ++i) {
        const uint16_t offset = (uint16_t)(0x10u + (uint16_t)i * 4u);
        uint32_t original_low = 0u;
        uint32_t original_high = 0u;
        uint32_t mask_low = 0u;
        uint32_t mask_high = 0u;
        uint32_t mask32;
        uint64_t mask64;
        uint64_t size;
        uint64_t base;
        uint8_t is_io;
        uint8_t is_64bit = 0u;
        uint8_t memory_type = 0u;

        read32_locked(pci, bus, device, function, offset, &original_low);
        if (original_low == UINT32_MAX) {
            result = -5;
            break;
        }
        is_io = (uint8_t)(original_low & 1u);
        if (is_io != 0u && (original_low & UINT32_C(0x00000002)) != 0u) {
            /* Bit 1 is reserved in an I/O BAR and must never be truncated. */
            result = -5;
            break;
        }
        if (is_io == 0u) {
            memory_type = (uint8_t)((original_low >> 1) & 3u);
            if (memory_type == 3u) {
                result = -5;
                break;
            }
            if (memory_type == 2u) {
                if ((uint8_t)(i + 1u) >= bar_count) {
                    result = -5;
                    break;
                }
                is_64bit = 1u;
                read32_locked(pci, bus, device, function,
                              (uint16_t)(offset + 4u), &original_high);
            }
        }

        /* Disable decoding/bus mastering before writing sizing masks. */
        write32_locked(pci, bus, device, function, offset, UINT32_MAX);
        if (is_64bit != 0u)
            write32_locked(pci, bus, device, function,
                           (uint16_t)(offset + 4u), UINT32_MAX);
        read32_locked(pci, bus, device, function, offset, &mask_low);
        if (is_64bit != 0u)
            read32_locked(pci, bus, device, function,
                          (uint16_t)(offset + 4u), &mask_high);

        /* Restore BAR values before interpreting or returning the mask. */
        if (is_64bit != 0u)
            write32_locked(pci, bus, device, function,
                           (uint16_t)(offset + 4u), original_high);
        write32_locked(pci, bus, device, function, offset, original_low);
        {
            uint32_t verify_low = 0u;
            uint32_t verify_high = 0u;
            read32_locked(pci, bus, device, function, offset, &verify_low);
            if (is_64bit != 0u)
                read32_locked(pci, bus, device, function,
                              (uint16_t)(offset + 4u), &verify_high);
            if (verify_low != original_low ||
                (is_64bit != 0u && verify_high != original_high)) {
                result = -6;
                break;
            }
        }

        if (is_io != 0u) {
            /* Bit 1 is reserved in the I/O BAR sizing mask as well. */
            if ((mask_low & UINT32_C(0x00000002)) != 0u) {
                result = -5;
                break;
            }
            mask32 = mask_low & UINT32_C(0xFFFFFFFC);
            size = (uint64_t)(uint32_t)(~mask32 + 1u);
            base = (uint64_t)(original_low & UINT32_C(0xFFFFFFFC));
        } else if (is_64bit != 0u) {
            mask64 = ((uint64_t)mask_high << 32) |
                     (uint64_t)(mask_low & UINT32_C(0xFFFFFFF0));
            size = mask64 == 0u ? 0u : (~mask64 + UINT64_C(1));
            base = ((uint64_t)original_high << 32) |
                   (uint64_t)(original_low & UINT32_C(0xFFFFFFF0));
        } else if (memory_type == 1u) {
            /*
             * Below-1-MiB BARs have only a 20-bit address field. Bits 31:20
             * are reserved in both the programmed BAR and the sizing mask;
             * accepting them would silently truncate an invalid resource.
             */
            if ((original_low & UINT32_C(0xFFF00000)) != 0u ||
                (mask_low & UINT32_C(0xFFF00000)) != 0u) {
                result = -5;
                break;
            }
            mask32 = mask_low & UINT32_C(0x000FFFF0);
            size = (uint64_t)((~mask32 & UINT32_C(0x000FFFFF)) + 1u);
            base = (uint64_t)(original_low & UINT32_C(0x000FFFF0));
        } else {
            mask32 = mask_low & UINT32_C(0xFFFFFFF0);
            size = (uint64_t)(uint32_t)(~mask32 + 1u);
            base = (uint64_t)(original_low & UINT32_C(0xFFFFFFF0));
        }

        if (size != 0u) {
            if ((size & (size - 1u)) != 0u ||
                (base != 0u && (base & (size - 1u)) != 0u)) {
                result = -7;
                break;
            }
            sizes[i] = size;
        }
        if (is_64bit != 0u) {
            sizes[i + 1u] = 0u;
            ++i;
        }
    }

restore_command:
    /*
     * Restore I/O and Memory Space decoding to their original states, but
     * leave Bus Master disabled. A sizing probe is not authorization to resume
     * device DMA.
     */
    write16_locked(pci, io16, bus, device, function, NUS_PCI_COMMAND_OFFSET,
        (uint16_t)(original_command &
                   (uint16_t)~NUS_PCI_COMMAND_BUS_MASTER));
    verified_command = read16_locked(
        pci, io16, bus, device, function, NUS_PCI_COMMAND_OFFSET);
    pci->io.unlock(pci->io.context);
    if ((verified_command & NUS_PCI_COMMAND_BUS_MASTER) != 0u ||
        (verified_command & (NUS_PCI_COMMAND_IO_SPACE |
                             NUS_PCI_COMMAND_MEMORY_SPACE)) !=
        (original_command & (NUS_PCI_COMMAND_IO_SPACE |
                             NUS_PCI_COMMAND_MEMORY_SPACE)))
        result = -8;
    if (result != 0) {
        for (i = 0u; i < NUS_PCI_CONFIG_BAR_COUNT; ++i) sizes[i] = 0u;
    }
    return result;
}

int nus_pci_cf8cfc_enable_memory_space(nus_pci_cf8cfc *pci,
                                       const nus_pci_io16 *io16,
                                       uint8_t bus, uint8_t device,
                                       uint8_t function) {
    uint16_t command;
    uint16_t verified;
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
    verified = io16->in16(io16->context, NUS_PCI_CONFIG_DATA_PORT);
    pci->io.unlock(pci->io.context);
    if ((verified & NUS_PCI_COMMAND_MEMORY_SPACE) == 0u) return -3;
    return 0;
}

int nus_pci_cf8cfc_enable_bus_master(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_pci_dma_ready *ready) {
    uint16_t command;
    uint16_t verified;
    if (!valid_location(pci, bus, device, function, NUS_PCI_COMMAND_OFFSET))
        return -1;
    if (io16 == 0 || io16->in16 == 0 || io16->out16 == 0) return -2;
    if (ready == 0 || ready->device_identified != 1u ||
        ready->memory_bar_mapped != 1u || ready->dma_buffers_ready != 1u ||
        ready->queues_configured != 1u) return -3;

    pci->io.lock(pci->io.context);
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, NUS_PCI_COMMAND_OFFSET));
    command = io16->in16(io16->context, NUS_PCI_CONFIG_DATA_PORT);
    if ((command & NUS_PCI_COMMAND_MEMORY_SPACE) == 0u) {
        pci->io.unlock(pci->io.context);
        return -4;
    }
    io16->out16(io16->context, NUS_PCI_CONFIG_DATA_PORT,
                (uint16_t)(command | NUS_PCI_COMMAND_BUS_MASTER));
    verified = io16->in16(io16->context, NUS_PCI_CONFIG_DATA_PORT);
    pci->io.unlock(pci->io.context);
    if ((verified & (NUS_PCI_COMMAND_MEMORY_SPACE |
                     NUS_PCI_COMMAND_BUS_MASTER)) !=
                    (NUS_PCI_COMMAND_MEMORY_SPACE |
                     NUS_PCI_COMMAND_BUS_MASTER)) return -5;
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

int nus_pci_cf8cfc_enable_bus_master_native(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    const nus_pci_dma_ready *ready) {
    const nus_pci_io16 native_io16 = { 0, native_in16, native_out16 };
    return nus_pci_cf8cfc_enable_bus_master(
        pci, &native_io16, bus, device, function, ready);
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

int nus_pci_cf8cfc_read_bar(nus_pci_cf8cfc *pci, uint8_t bus,
                            uint8_t device, uint8_t function,
                            uint8_t header_type, uint8_t bar_index,
                            nus_pci_bar_info *info) {
    uint32_t low = 0u;
    uint32_t previous = 0u;
    uint32_t high = 0u;
    uint64_t base = 0u;
    uint8_t bar_count;
    uint16_t offset;
    uint8_t memory_type;
    int result = 0;

    if (info == 0) return -1;
    info->physical_base = 0u;
    info->assigned = 0u;
    info->is_io = 0u;
    info->is_64bit = 0u;
    info->prefetchable = 0u;

    if (pci == 0) return -4;
    header_type = (uint8_t)(header_type & 0x7Fu);
    if (header_type == 0u) bar_count = 6u;
    else if (header_type == 1u) bar_count = 2u;
    else return -2;
    if (bar_index >= bar_count) return -3;

    offset = (uint16_t)(0x10u + ((uint16_t)bar_index * 4u));
    if (!valid_location(pci, bus, device, function, offset)) return -4;

    /* Keep all BAR dword reads in one CF8/CFC critical section. */
    pci->io.lock(pci->io.context);
    if (bar_index != 0u) {
        uint16_t previous_offset = (uint16_t)(offset - 4u);
        read32_locked(pci, bus, device, function, previous_offset, &previous);
        if ((previous & 1u) == 0u && ((previous >> 1) & 3u) == 2u) {
            result = -7; /* This slot is the upper half of a 64-bit BAR. */
            goto done;
        }
    }

    read32_locked(pci, bus, device, function, offset, &low);
    if ((low & 1u) != 0u) {
        if ((low & UINT32_C(0x00000002)) != 0u) {
            result = -9; /* Reserved I/O BAR bit 1 must be zero. */
            goto done;
        }
        base = (uint64_t)(low & 0xFFFFFFFCu);
        info->is_io = 1u;
    } else {
        memory_type = (uint8_t)((low >> 1) & 3u);
        if (memory_type == 3u) {
            result = -5;
            goto done;
        }
        info->prefetchable = (uint8_t)((low >> 3) & 1u);
        if (memory_type == 1u) {
            if ((low & 0xFFF00000u) != 0u) {
                result = -8;
                goto done;
            }
            base = (uint64_t)(low & 0x000FFFF0u);
        } else if (memory_type == 2u) {
            if ((uint8_t)(bar_index + 1u) >= bar_count) {
                result = -6;
                goto done;
            }
            read32_locked(pci, bus, device, function,
                          (uint16_t)(offset + 4u), &high);
            base = ((uint64_t)high << 32) |
                   (uint64_t)(low & 0xFFFFFFF0u);
            info->is_64bit = 1u;
        } else {
            base = (uint64_t)(low & 0xFFFFFFF0u);
        }
    }

    info->physical_base = base;
    info->assigned = (uint8_t)(base != 0u);

done:
    pci->io.unlock(pci->io.context);
    if (result != 0) {
        info->physical_base = 0u;
        info->assigned = 0u;
        info->is_io = 0u;
        info->is_64bit = 0u;
        info->prefetchable = 0u;
    }
    return result;
}

int nus_pci_cf8cfc_disable_bus_master(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function) {
    uint16_t command;
    uint16_t verified;
    if (!valid_location(pci, bus, device, function, NUS_PCI_COMMAND_OFFSET))
        return -1;
    if (io16 == 0 || io16->in16 == 0 || io16->out16 == 0) return -2;

    pci->io.lock(pci->io.context);
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, NUS_PCI_COMMAND_OFFSET));
    command = io16->in16(io16->context, NUS_PCI_CONFIG_DATA_PORT);
    io16->out16(io16->context, NUS_PCI_CONFIG_DATA_PORT,
                (uint16_t)(command & (uint16_t)~NUS_PCI_COMMAND_BUS_MASTER));
    verified = io16->in16(io16->context, NUS_PCI_CONFIG_DATA_PORT);
    pci->io.unlock(pci->io.context);

    if ((verified & NUS_PCI_COMMAND_BUS_MASTER) != 0u) return -3;
    return 0;
}

int nus_pci_cf8cfc_discover_flr(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    nus_pci_pcie_flr_info *info) {
    uint32_t status;
    uint32_t pointer_register;
    uint32_t capability_header;
    uint32_t device_capabilities;
    uint64_t visited = 0u;
    uint8_t pointer;
    unsigned int steps;
    int result = 0;

    if (info == 0) return -1;
    info->pcie_capability_found = 0u;
    info->pcie_capability_offset = 0u;
    info->flr_supported = 0u;
    if (!valid_location(pci, bus, device, function, 0x04u)) return -1;

    pci->io.lock(pci->io.context);
    read32_locked(pci, bus, device, function, 0x04u, &status);
    if ((status & (1u << 20)) == 0u) goto done;

    read32_locked(pci, bus, device, function, 0x34u, &pointer_register);
    pointer = (uint8_t)(pointer_register & 0xFFu);

    for (steps = 0u; steps < 48u && pointer != 0u; ++steps) {
        uint64_t bit;
        if (pointer < 0x40u || (pointer & 0x03u) != 0u) {
            result = -2;
            goto done;
        }
        bit = UINT64_C(1) << (pointer >> 2);
        if ((visited & bit) != 0u) {
            result = -2;
            goto done;
        }
        visited |= bit;

        read32_locked(pci, bus, device, function,
                      (uint16_t)pointer, &capability_header);
        if ((capability_header & 0xFFu) == 0x10u) {
            if (pointer > 0xF8u) {
                result = -2;
                goto done;
            }
            info->pcie_capability_found = 1u;
            info->pcie_capability_offset = pointer;
            read32_locked(pci, bus, device, function,
                          (uint16_t)(pointer + 4u), &device_capabilities);
            info->flr_supported =
                (uint8_t)((device_capabilities >> 28) & 1u);
            goto done;
        }
        pointer = (uint8_t)((capability_header >> 8) & 0xFFu);
    }
    if (pointer != 0u) result = -2;

done:
    pci->io.unlock(pci->io.context);
    if (result != 0) {
        info->pcie_capability_found = 0u;
        info->pcie_capability_offset = 0u;
        info->flr_supported = 0u;
    }
    return result;
}


int nus_pci_cf8cfc_initiate_flr(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_pci_flr_quiesce *quiesce,
    nus_pci_delay_us_fn delay_us, void *delay_context) {
    nus_pci_pcie_flr_info flr;
    uint32_t command_register;
    uint32_t capability_header;
    uint32_t device_capabilities;
    uint16_t device_control_offset;
    uint16_t device_control;
    uint16_t data_port;
    uint8_t capability_offset;
    int result;

    if (!valid_location(pci, bus, device, function, NUS_PCI_COMMAND_OFFSET) ||
        io16 == 0 || io16->in16 == 0 || io16->out16 == 0 ||
        quiesce == 0 || delay_us == 0)
        return -1;

    if (quiesce->driver_quiesced != 1u ||
        quiesce->dma_requests_retired != 1u ||
        quiesce->interrupts_masked != 1u ||
        quiesce->interrupts_synchronized != 1u)
        return -2;

    result = nus_pci_cf8cfc_discover_flr(
        pci, bus, device, function, &flr);
    if (result != 0 || flr.pcie_capability_found == 0u ||
        flr.flr_supported == 0u)
        return -4;

    capability_offset = flr.pcie_capability_offset;
    if (capability_offset > 0xF4u) return -5;
    device_control_offset = (uint16_t)(capability_offset + 0x08u);
    data_port = (uint16_t)(NUS_PCI_CONFIG_DATA_PORT +
                           (device_control_offset & 0x02u));

    /*
     * Revalidate capability and Bus Master under the same transport lock as
     * the FLR write. This closes the gap between discovery and initiation for
     * all users serialized by this PCI transport.
     */
    pci->io.lock(pci->io.context);
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, NUS_PCI_COMMAND_OFFSET));
    command_register = pci->io.in32(pci->io.context, NUS_PCI_CONFIG_DATA_PORT);
    if ((((uint16_t)command_register) & NUS_PCI_COMMAND_BUS_MASTER) != 0u) {
        pci->io.unlock(pci->io.context);
        return -3;
    }

    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, capability_offset));
    capability_header = pci->io.in32(pci->io.context, NUS_PCI_CONFIG_DATA_PORT);
    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function,
                                 (uint16_t)(capability_offset + 0x04u)));
    device_capabilities = pci->io.in32(pci->io.context, NUS_PCI_CONFIG_DATA_PORT);
    if ((capability_header & 0xFFu) != 0x10u ||
        ((device_capabilities >> 28) & 1u) == 0u) {
        pci->io.unlock(pci->io.context);
        return -5;
    }

    pci->io.out32(pci->io.context, NUS_PCI_CONFIG_ADDRESS_PORT,
                  config_address(bus, device, function, device_control_offset));
    device_control = io16->in16(io16->context, data_port);
    io16->out16(io16->context, data_port,
                (uint16_t)(device_control | NUS_PCI_FLR_DEVICE_CONTROL_BIT));
    pci->io.unlock(pci->io.context);

    /*
     * PCIe FLR requires software to wait at least 100 ms before accessing
     * configuration space again. Do not hold the config lock during this wait.
     */
    delay_us(delay_context, NUS_PCI_FLR_MINIMUM_DELAY_US);
    return 0;
}


int nus_pci_cf8cfc_verify_post_flr(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    uint16_t expected_vendor_id, uint16_t expected_device_id,
    nus_pci_post_flr_snapshot *snapshot) {
    uint32_t identity;
    uint32_t command_status;
    uint32_t class_revision;
    uint32_t header_register;
    nus_pci_post_flr_snapshot result;

    if (snapshot == 0 ||
        !valid_location(pci, bus, device, function, 0x0Cu) ||
        expected_vendor_id == 0xFFFFu || expected_vendor_id == 0u ||
        expected_device_id == 0xFFFFu || expected_device_id == 0u)
        return -1;

    snapshot->vendor_id = 0u;
    snapshot->device_id = 0u;
    snapshot->command = 0u;
    snapshot->revision_id = 0u;
    snapshot->class_code = 0u;
    snapshot->subclass = 0u;
    snapshot->programming_interface = 0u;
    snapshot->header_type = 0u;

    pci->io.lock(pci->io.context);
    read32_locked(pci, bus, device, function, 0x00u, &identity);
    read32_locked(pci, bus, device, function, 0x04u, &command_status);
    read32_locked(pci, bus, device, function, 0x08u, &class_revision);
    read32_locked(pci, bus, device, function, 0x0Cu, &header_register);
    pci->io.unlock(pci->io.context);

    result.vendor_id = (uint16_t)(identity & 0xFFFFu);
    result.device_id = (uint16_t)(identity >> 16);
    result.command = (uint16_t)(command_status & 0xFFFFu);
    result.revision_id = (uint8_t)(class_revision & 0xFFu);
    result.programming_interface = (uint8_t)(class_revision >> 8);
    result.subclass = (uint8_t)(class_revision >> 16);
    result.class_code = (uint8_t)(class_revision >> 24);
    result.header_type = (uint8_t)(header_register >> 16);

    if (result.vendor_id == 0xFFFFu || result.vendor_id == 0u)
        return -2;
    if (result.vendor_id != expected_vendor_id ||
        result.device_id != expected_device_id)
        return -3;
    if ((result.command & NUS_PCI_COMMAND_BUS_MASTER) != 0u)
        return -4;

    *snapshot = result;
    return 0;
}
