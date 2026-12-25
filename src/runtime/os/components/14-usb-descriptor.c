#include "14-usb-descriptor.h"

int nus_usb_descriptor_read(const uint8_t *p, size_t n, nus_usb_descriptor *o) {
    if (p == 0 || o == 0 || n < 2u) return 0;
    if (p[0] < 2u || (size_t)p[0] > n) return 0;
    o->length = p[0];
    o->type = p[1];
    o->bytes = p;
    return 1;
}

int nus_usb_descriptor_standard_validate(const nus_usb_descriptor *d) {
    if (d == 0 || d->bytes == 0 || d->length < 2u) return 0;
    if (d->bytes[0] != d->length || d->bytes[1] != d->type) return 0;

    switch (d->type) {
        case 1u: /* Device */
            return d->length == 18u;
        case 2u: /* Configuration */
            return d->length == 9u;
        case 3u: /* String: UTF-16LE payload must contain whole code units. */
            return d->length >= 2u && (d->length & 1u) == 0u;
        case 4u: /* Interface */
            return d->length == 9u;
        case 5u: /* Endpoint */
            return d->length == 7u;
        default:
            return 0;
    }
}

int nus_usb_descriptor_chain_validate(const uint8_t *p, size_t n, size_t *count) {
    size_t offset = 0u;
    size_t descriptors = 0u;
    if (p == 0 || count == 0 || n == 0u) return 0;
    while (offset < n) {
        size_t length;
        if (n - offset < 2u) return 0;
        length = (size_t)p[offset];
        if (length < 2u || length > n - offset) return 0;
        offset += length;
        ++descriptors;
    }
    *count = descriptors;
    return 1;
}
