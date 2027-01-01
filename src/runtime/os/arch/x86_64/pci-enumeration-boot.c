#include "pci-config.h"
#include "virtio-block-pci-discovery.h"
#include "../../components/09-multiboot2-root-device.h"
#include "../../components/09-initramfs-rofs.h"
#include "initramfs-native-boot.h"

#include <stddef.h>

#include <stdint.h>

typedef struct nus_pci_boot_lock {
    uint64_t saved_flags;
} nus_pci_boot_lock;

static uint32_t pci_in32(void *context, uint16_t port) {
    (void)context;
    return nus_x86_64_in32(port);
}

static void pci_out32(void *context, uint16_t port, uint32_t value) {
    (void)context;
    nus_x86_64_out32(port, value);
}

/* BSP boot lock: preserve/restore IF around the CF8/CFC transaction.
 * This boot-stage lock is not a substitute for a per-CPU SMP lock.
 */
static void pci_irq_lock(void *context) {
    nus_pci_boot_lock *lock = (nus_pci_boot_lock *)context;
    uint64_t flags;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
    lock->saved_flags = flags;
}

static void pci_irq_unlock(void *context) {
    nus_pci_boot_lock *lock = (nus_pci_boot_lock *)context;
    uint64_t flags = lock->saved_flags;
    __asm__ volatile ("pushq %0; popfq" : : "r"(flags) : "memory", "cc");
}

static void serial_byte(uint8_t value) {
    uint32_t budget = 100000u;
    while (budget-- != 0u) {
        uint8_t status;
        __asm__ volatile ("inb %w1, %0" : "=a"(status) : "Nd"((uint16_t)0x3FDu));
        if ((status & 0x20u) != 0u) break;
    }
    __asm__ volatile ("outb %0, %w1" : : "a"(value), "Nd"((uint16_t)0x3F8u));
}

static void serial_text(const char *text) {
    while (*text != '\0') serial_byte((uint8_t)*text++);
}

static void serial_hex32(uint32_t value) {
    static const char digits[] = "0123456789ABCDEF";
    for (int shift = 28; shift >= 0; shift -= 4) {
        serial_byte((uint8_t)digits[(value >> shift) & 0x0Fu]);
    }
}

static int scan_function(nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device,
                         uint8_t function, uint32_t *found) {
    uint32_t identity;
    if (nus_pci_cf8cfc_read32(pci, bus, device, function, 0x00u, &identity) != 0) return -1;
    if ((identity & 0xFFFFu) == 0xFFFFu) return 0;
    ++(*found);
    return 1;
}

/* Phase 597: bind and exercise the real bootstrap PMM through its direct map. */
extern int nusantara_kernel_native_bootstrap_pmm_probe(void);
extern int nusantara_kernel_native_bootstrap_dma_probe(void);

/* Called from the 64-bit kernel bootstrap in Ring 0 before the boot sentinel. */
int nusantara_kernel_native_pci_probe(const void *multiboot_info, size_t multiboot_info_bytes) {
    nus_pci_cf8cfc pci;
    nus_pci_boot_lock lock = { 0u };
    nus_pci_io io = {
        &lock,
        pci_in32,
        pci_out32,
        pci_irq_lock,
        pci_irq_unlock
    };
    uint32_t found = 0u;
    nus_virtio_blk_pci_candidate virtio_candidates[8];
    uint16_t virtio_count = 0u;
    uint16_t virtio_malformed = 0u;
    int virtio_parse_error = 0;
    int initramfs_status;
    nus_mb2_root_device root_device;
    nus_mb2_root_result root_result =
        nus_mb2_parse_root_device(multiboot_info, multiboot_info_bytes, &root_device);

    if (root_result != NUS_MB2_ROOT_OK) {
        serial_text("NUSANTARA_ROOT_DEVICE_PARSE_FAILED\r\n");
        return -6;
    }
    if (root_device.kind == NUS_MB2_ROOT_PARTUUID) {
        serial_text("NUSANTARA_ROOT_PARTUUID_OK ");
        serial_text(root_device.partuuid);
        serial_text("\r\n");
    } else {
        serial_text("NUSANTARA_ROOT_DEVICE_UNSET\r\n");
    }

    initramfs_status = nusantara_kernel_native_initramfs_probe(
        multiboot_info, multiboot_info_bytes);
    if (initramfs_status != 0) {
        serial_text("NUSANTARA_INITRAMFS_NATIVE_VALIDATION_FAILED status=0x");
        serial_hex32((uint32_t)(int32_t)initramfs_status);
        serial_text("\r\n");
        return -9;
    }
    serial_text("NUSANTARA_INITRAMFS_MODULE_RESERVED_AND_VALIDATED\r\n");
    serial_text("NUSANTARA_INITRAMFS_READONLY_ROOT_MOUNTED entries=0x");
    serial_hex32((uint32_t)nus_initramfs_rofs_entry_count());
    serial_text("\r\n");

    if (nusantara_kernel_native_bootstrap_pmm_probe() != 0) {
        serial_text("NUSANTARA_BOOTSTRAP_PMM_RUNTIME_FAILED\r\n");
        return -5;
    }
    serial_text("NUSANTARA_BOOTSTRAP_PMM_RUNTIME_OK\r\n");
    if (nusantara_kernel_native_bootstrap_dma_probe() != 0) {
        serial_text("NUSANTARA_BOOTSTRAP_DMA_RUNTIME_FAILED\r\n");
        return -8;
    }


    if (nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) != 0) {
        serial_text("NUSANTARA_PCI_ENUMERATION_FAILED init\r\n");
        return -1;
    }

    for (uint16_t bus = 0u; bus <= 255u; ++bus) {
        for (uint8_t device = 0u; device < 32u; ++device) {
            uint32_t header;
            int first = scan_function(&pci, (uint8_t)bus, device, 0u, &found);
            if (first < 0) {
                serial_text("NUSANTARA_PCI_ENUMERATION_FAILED read\r\n");
                return -2;
            }
            if (first == 0) continue;
            if (nus_pci_cf8cfc_read32(&pci, (uint8_t)bus, device, 0u, 0x0Cu, &header) != 0) {
                serial_text("NUSANTARA_PCI_ENUMERATION_FAILED header\r\n");
                return -3;
            }
            if (((header >> 16) & 0x80u) == 0u) continue;
            for (uint8_t function = 1u; function < 8u; ++function) {
                int result = scan_function(&pci, (uint8_t)bus, device, function, &found);
                if (result < 0) {
                    serial_text("NUSANTARA_PCI_ENUMERATION_FAILED function\r\n");
                    return -4;
                }
            }
        }
    }

    serial_text("NUSANTARA_PCI_ENUMERATION_OK count=0x");
    serial_hex32(found);
    serial_text("\r\n");

    /*
     * Phase 649: discover real modern VirtIO Block functions while the PCI
     * transport remains read-only. This is enumeration evidence only:
     * BARs are not mapped and Bus Master Enable remains clear.
     */
    {
        int discovery = nus_virtio_blk_pci_discover_ex(
            &pci, virtio_candidates, 8u, &virtio_count, &virtio_malformed,
            &virtio_parse_error);
        if (discovery != 0) {
            serial_text("NUSANTARA_VIRTIO_BLK_PCI_DISCOVERY_FAILED status=0x");
            serial_hex32((uint32_t)(int32_t)discovery);
            serial_text(" malformed=0x");
            serial_hex32(virtio_malformed);
            serial_text(" parse_error=0x");
            serial_hex32((uint32_t)(int32_t)virtio_parse_error);
            serial_text("\r\n");
            return -7;
        }
        serial_text("NUSANTARA_VIRTIO_BLK_PCI_DISCOVERY_OK count=0x");
        serial_hex32(virtio_count);
        serial_text("\r\n");
        if (virtio_count != 0u) {
            serial_text("NUSANTARA_VIRTIO_BLK_PCI_FIRST_BDF=");
            serial_hex32(((uint32_t)virtio_candidates[0].bus << 16) |
                         ((uint32_t)virtio_candidates[0].device << 8) |
                         virtio_candidates[0].function);
            serial_text("\r\n");
        }
    }
    return 0;
}
