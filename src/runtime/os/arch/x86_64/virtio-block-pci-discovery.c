#include "virtio-block-pci-discovery.h"

#include <stddef.h>

typedef struct nus_virtio_blk_pci_reader {
    nus_pci_cf8cfc *pci;
    uint8_t bus;
    uint8_t device;
    uint8_t function;
} nus_virtio_blk_pci_reader;

static void clear_candidate(nus_virtio_blk_pci_candidate *candidate) {
    unsigned char *bytes = (unsigned char *)candidate;
    size_t i;
    for (i = 0u; i < sizeof(*candidate); ++i) bytes[i] = 0u;
}

static void clear_candidates(nus_virtio_blk_pci_candidate *candidates,
                             uint16_t capacity) {
    uint16_t i;
    for (i = 0u; i < capacity; ++i) clear_candidate(&candidates[i]);
}

static int read_function_word(void *opaque, uint16_t offset, uint32_t *value) {
    nus_virtio_blk_pci_reader *reader = (nus_virtio_blk_pci_reader *)opaque;
    return nus_pci_cf8cfc_read32(reader->pci, reader->bus, reader->device,
                                 reader->function, offset, value);
}

static int read_word(nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device,
                     uint8_t function, uint16_t offset, uint32_t *value) {
    return nus_pci_cf8cfc_read32(pci, bus, device, function, offset, value);
}

int nus_virtio_blk_pci_discover_ex(
    nus_pci_cf8cfc *pci,
    nus_virtio_blk_pci_candidate *candidates,
    uint16_t candidate_capacity,
    uint16_t *count_out,
    uint16_t *malformed_out,
    int *parse_error_out) {
    uint16_t total = 0u;
    uint16_t malformed = 0u;
    uint16_t bus;

    if (count_out != NULL) *count_out = 0u;
    if (malformed_out != NULL) *malformed_out = 0u;
    if (parse_error_out != NULL) *parse_error_out = 0;
    if (pci == NULL || candidates == NULL || candidate_capacity == 0u ||
        count_out == NULL || malformed_out == NULL) return -1;
    clear_candidates(candidates, candidate_capacity);

    for (bus = pci->bus_first; bus <= (uint16_t)pci->bus_last; ++bus) {
        uint8_t device;
        for (device = 0u; device < 32u; ++device) {
            uint32_t id_word;
            uint32_t header_word;
            uint8_t function_limit;
            uint8_t function;

            if (read_word(pci, (uint8_t)bus, device, 0u, 0x00u,
                          &id_word) != 0 ||
                read_word(pci, (uint8_t)bus, device, 0u, 0x0Cu,
                          &header_word) != 0) return -1;
            if ((uint16_t)id_word == 0xFFFFu) continue;

            function_limit = ((header_word >> 23) & 1u) != 0u ? 8u : 1u;
            for (function = 0u; function < function_limit; ++function) {
                uint32_t function_id;
                uint32_t function_header;
                uint32_t pointer_word;
                uint16_t vendor;
                uint16_t product;
                nus_virtio_blk_pci_reader reader;
                nus_virtio_blk_pci_candidate candidate;
                int parse_result;

                if (function == 0u) {
                    function_id = id_word;
                    function_header = header_word;
                } else {
                    if (read_word(pci, (uint8_t)bus, device, function, 0x00u,
                                  &function_id) != 0 ||
                        read_word(pci, (uint8_t)bus, device, function, 0x0Cu,
                                  &function_header) != 0) return -1;
                    if ((uint16_t)function_id == 0xFFFFu) continue;
                }

                vendor = (uint16_t)function_id;
                product = (uint16_t)(function_id >> 16);
                if (vendor != NUS_VIRTIO_PCI_VENDOR_ID ||
                    product != NUS_VIRTIO_BLK_PCI_DEVICE_ID) continue;

                if (read_word(pci, (uint8_t)bus, device, function, 0x34u,
                              &pointer_word) != 0) return -1;
                clear_candidate(&candidate);
                reader.pci = pci;
                reader.bus = (uint8_t)bus;
                reader.device = device;
                reader.function = function;
                parse_result = nus_virtio_pci_parse_capabilities(
                    read_function_word, &reader, vendor, product,
                    (uint8_t)pointer_word, &candidate.capabilities);
                if (parse_result != 0) {
                    if (parse_error_out != NULL && *parse_error_out == 0)
                        *parse_error_out = parse_result;
                    if (malformed != UINT16_MAX) ++malformed;
                    continue;
                }

                candidate.bus = (uint8_t)bus;
                candidate.device = device;
                candidate.function = function;
                candidate.header_type =
                    (uint8_t)((function_header >> 16) & 0x7Fu);
                if (total < candidate_capacity)
                    candidates[total] = candidate;
                if (total != UINT16_MAX) ++total;
            }
        }
        if (bus == 255u) break;
    }

    *count_out = total;
    *malformed_out = malformed;
    if (total > candidate_capacity) return -2;
    if (malformed != 0u) return -3;
    return 0;
}

int nus_virtio_blk_pci_discover(
    nus_pci_cf8cfc *pci,
    nus_virtio_blk_pci_candidate *candidates,
    uint16_t candidate_capacity,
    uint16_t *count_out,
    uint16_t *malformed_out) {
    return nus_virtio_blk_pci_discover_ex(
        pci, candidates, candidate_capacity, count_out, malformed_out, NULL);
}
