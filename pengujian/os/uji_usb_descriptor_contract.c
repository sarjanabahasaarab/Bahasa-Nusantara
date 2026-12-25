#include "../../src/runtime/os/components/14-usb-descriptor.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>

int main(void) {
    static const uint8_t device[] = {18u, 1u, 0x00u, 0x02u, 0u, 0u, 0u, 64u,
                                     0u, 0u, 0u, 0u, 0u, 0u, 1u, 2u, 3u, 1u};
    static const uint8_t configuration[] = {9u, 2u, 0x20u, 0x00u, 1u, 1u, 0u, 0x80u, 50u};
    static const uint8_t interface_desc[] = {9u, 4u, 0u, 0u, 1u, 3u, 1u, 1u, 0u};
    static const uint8_t endpoint[] = {7u, 5u, 0x81u, 3u, 8u, 0u, 10u};
    static const uint8_t string_ok[] = {4u, 3u, 0x41u, 0u};
    static const uint8_t string_odd[] = {3u, 3u, 0x41u};
    static const uint8_t chain[] = {
        9u, 2u, 0x20u, 0x00u, 1u, 1u, 0u, 0x80u, 50u,
        9u, 4u, 0u, 0u, 1u, 3u, 1u, 1u, 0u,
        7u, 5u, 0x81u, 3u, 8u, 0u, 10u
    };
    static const uint8_t short_length[] = {1u, 2u};
    static const uint8_t overrun[] = {4u, 2u, 0u};
    static const uint8_t truncated_header[] = {2u, 1u, 2u};
    uint8_t sentinel = 0u;
    nus_usb_descriptor descriptor = {0xA5u, 0x5Au, &sentinel};
    size_t count = 0xBEEFu;

    assert(nus_usb_descriptor_read(device, sizeof(device), &descriptor) == 1);
    assert(descriptor.length == 18u);
    assert(descriptor.type == 1u);
    assert(descriptor.bytes == device);
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 1);

    assert(nus_usb_descriptor_read(configuration, sizeof(configuration), &descriptor) == 1);
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 1);
    assert(nus_usb_descriptor_read(interface_desc, sizeof(interface_desc), &descriptor) == 1);
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 1);
    assert(nus_usb_descriptor_read(endpoint, sizeof(endpoint), &descriptor) == 1);
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 1);
    assert(nus_usb_descriptor_read(string_ok, sizeof(string_ok), &descriptor) == 1);
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 1);
    assert(nus_usb_descriptor_read(string_odd, sizeof(string_odd), &descriptor) == 1);
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 0);

    descriptor.type = 99u;
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 0);
    descriptor.type = 1u;
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 0);
    assert(nus_usb_descriptor_standard_validate(0) == 0);
    descriptor.length = 1u;
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 0);
    descriptor.length = 18u;
    descriptor.bytes = 0;
    assert(nus_usb_descriptor_standard_validate(&descriptor) == 0);

    descriptor.length = 0xA5u;
    descriptor.type = 0x5Au;
    descriptor.bytes = &sentinel;
    assert(nus_usb_descriptor_read(0, sizeof(device), &descriptor) == 0);
    assert(nus_usb_descriptor_read(device, sizeof(device), 0) == 0);
    assert(nus_usb_descriptor_read(device, 1u, &descriptor) == 0);
    assert(nus_usb_descriptor_read(short_length, sizeof(short_length), &descriptor) == 0);
    assert(nus_usb_descriptor_read(overrun, sizeof(overrun), &descriptor) == 0);
    assert(descriptor.length == 0xA5u);
    assert(descriptor.type == 0x5Au);
    assert(descriptor.bytes == &sentinel);

    assert(nus_usb_descriptor_chain_validate(chain, sizeof(chain), &count) == 1);
    assert(count == 3u);

    count = 0xBEEFu;
    assert(nus_usb_descriptor_chain_validate(0, sizeof(chain), &count) == 0);
    assert(count == 0xBEEFu);
    assert(nus_usb_descriptor_chain_validate(chain, 0u, &count) == 0);
    assert(count == 0xBEEFu);
    assert(nus_usb_descriptor_chain_validate(chain, sizeof(chain), 0) == 0);
    assert(nus_usb_descriptor_chain_validate(short_length, sizeof(short_length), &count) == 0);
    assert(count == 0xBEEFu);
    assert(nus_usb_descriptor_chain_validate(overrun, sizeof(overrun), &count) == 0);
    assert(count == 0xBEEFu);
    assert(nus_usb_descriptor_chain_validate(truncated_header, sizeof(truncated_header), &count) == 0);
    assert(count == 0xBEEFu);

    return 0;
}
