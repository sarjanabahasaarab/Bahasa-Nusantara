#include "virtio-pci.h"

#define PCI_CONFIG_SPACE_LIMIT 256u
#define PCI_CAPABILITY_MIN 0x40u
#define PCI_STATUS_CAPABILITIES 0x10u
#define PCI_CAPABILITY_LIST_ID 0x09u
#define PCI_CAPABILITY_LIST_NEXT 0x01u
#define PCI_CAPABILITY_LIST_LENGTH 0x02u
#define VIRTIO_CAP_CFG_TYPE 0x03u
#define VIRTIO_CAP_BAR 0x04u
#define VIRTIO_CAP_OFFSET 0x08u
#define VIRTIO_CAP_LENGTH 0x0Cu
#define VIRTIO_NOTIFY_MULTIPLIER 0x10u

static int read_byte(nus_virtio_pci_read32_fn read32, void *context,
                     uint16_t offset, uint8_t *value) {
    uint32_t word;
    uint16_t aligned = (uint16_t)(offset & 0xFCu);
    unsigned shift = (unsigned)(offset & 3u) * 8u;
    if (offset >= PCI_CONFIG_SPACE_LIMIT || read32(context, aligned, &word) != 0) return -1;
    *value = (uint8_t)(word >> shift);
    return 0;
}

static int read_u32(nus_virtio_pci_read32_fn read32, void *context,
                    uint16_t offset, uint32_t *value) {
    if (offset > PCI_CONFIG_SPACE_LIMIT - 4u || (offset & 3u) != 0u) return -1;
    return read32(context, offset, value);
}

int nus_virtio_pci_parse_capabilities(nus_virtio_pci_read32_fn read32,
                                      void *context,
                                      uint16_t vendor_id,
                                      uint16_t device_id,
                                      uint8_t capabilities_pointer,
                                      nus_virtio_pci_capability_set *result) {
    uint8_t visited[PCI_CONFIG_SPACE_LIMIT] = { 0u };
    uint8_t pointer = capabilities_pointer;
    uint8_t status_low;
    uint8_t seen_types = 0u;
    uint32_t status_word;
    if (read32 == 0 || result == 0) return -1;
    if (vendor_id != NUS_VIRTIO_PCI_VENDOR_ID || device_id < 0x1040u || device_id > 0x107Fu) return -2;
    if (read_u32(read32, context, 0x04u, &status_word) != 0) return -3;
    status_low = (uint8_t)(status_word >> 16);
    if ((status_low & PCI_STATUS_CAPABILITIES) == 0u) return -4;
    if (pointer < PCI_CAPABILITY_MIN || pointer > 0xFCu || (pointer & 3u) != 0u) return -5;

    result->vendor_id = vendor_id;
    result->device_id = device_id;
    result->count = 0u;

    while (pointer != 0u) {
        uint8_t id, next, cap_len;
        if (pointer < PCI_CAPABILITY_MIN || pointer > 0xFCu || (pointer & 3u) != 0u) return -6;
        if (visited[pointer] != 0u) return -7;
        visited[pointer] = 1u;
        if (read_byte(read32, context, pointer, &id) != 0 ||
            read_byte(read32, context, (uint16_t)(pointer + 1u), &next) != 0 ||
            read_byte(read32, context, (uint16_t)(pointer + 2u), &cap_len) != 0) return -8;
        if (next != 0u && (next < PCI_CAPABILITY_MIN || next > 0xFCu || (next & 3u) != 0u)) return -9;
        if (id == PCI_CAPABILITY_LIST_ID) {
            uint8_t cfg_type, bar;
            uint32_t offset, length, multiplier = 0u;
            if (cap_len < 16u || (uint16_t)pointer + cap_len > PCI_CONFIG_SPACE_LIMIT) return -10;
            if (read_byte(read32, context, (uint16_t)(pointer + VIRTIO_CAP_CFG_TYPE), &cfg_type) != 0 ||
                read_byte(read32, context, (uint16_t)(pointer + VIRTIO_CAP_BAR), &bar) != 0 ||
                read_u32(read32, context, (uint16_t)(pointer + VIRTIO_CAP_OFFSET), &offset) != 0 ||
                read_u32(read32, context, (uint16_t)(pointer + VIRTIO_CAP_LENGTH), &length) != 0) return -11;
            if (cfg_type >= NUS_VIRTIO_PCI_CAP_COMMON && cfg_type <= NUS_VIRTIO_PCI_CAP_PCI_CFG) {
                uint8_t type_bit = (uint8_t)(1u << (cfg_type - 1u));
                if ((seen_types & type_bit) != 0u) return -15;
                seen_types = (uint8_t)(seen_types | type_bit);

                /*
                 * PCI_CFG is a writable configuration selector, not an
                 * addressable MMIO region. Reset values such as BAR=0xff,
                 * offset=UINT32_MAX and length=0 are therefore not malformed
                 * BAR mappings. Normalize it to a non-addressable record.
                 */
                if (cfg_type == NUS_VIRTIO_PCI_CAP_PCI_CFG) {
                    /*
                     * PCI_CFG is an optional configuration-space selector,
                     * not an MMIO region consumed by this read-only parser.
                     * Firmware/QEMU may expose BAR=0 or 0xff, arbitrary
                     * selector offset, and zero length. Never map or validate
                     * it as a BAR range here; publish a non-addressable
                     * normalized record. Real MMIO capabilities remain strict.
                     */
                    bar = 0u;
                    offset = 0u;
                    length = 0u;
                } else {
                    if (bar > 5u) return -12;
                    if (length == 0u) return -16;
                    if (offset > UINT32_MAX - length) return -17;
                }

                if (cfg_type == NUS_VIRTIO_PCI_CAP_NOTIFY) {
                    if (cap_len < 20u || read_u32(read32, context, (uint16_t)(pointer + VIRTIO_NOTIFY_MULTIPLIER), &multiplier) != 0) return -14;
                }
                result->entries[result->count].cfg_type = cfg_type;
                result->entries[result->count].bar = bar;
                result->entries[result->count].offset = offset;
                result->entries[result->count].length = length;
                result->entries[result->count].notify_multiplier = multiplier;
                result->entries[result->count].has_notify_multiplier = (uint8_t)(cfg_type == NUS_VIRTIO_PCI_CAP_NOTIFY);
                ++result->count;
            }
        }
        pointer = next;
    }
    return 0;
}
