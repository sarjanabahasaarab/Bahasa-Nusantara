#include "../../src/runtime/os/components/11-ps2-set1.h"
#include <assert.h>
#include <stdint.h>

int main(void) {
    nus_ps2_set1_decoder decoder;
    nus_ps2_set1_event event = {0x55u, 0x66u, 0x77u};

    assert(nus_ps2_set1_feed(0, 0x1Eu, &event) == NUS_PS2_SET1_INVALID);
    decoder.extended_prefix = 2u; /* deterministic malformed decoder state */
    decoder.pause_index = 0u;
    assert(nus_ps2_set1_feed(&decoder, 0x1Eu, &event) == NUS_PS2_SET1_INVALID);
    nus_ps2_set1_decoder_init(&decoder);

    assert(nus_ps2_set1_feed(&decoder, 0x1Eu, &event) == NUS_PS2_SET1_EVENT);
    assert(event.scan_code == 0x1Eu && event.extended == 0u && event.pressed == 1u);

    assert(nus_ps2_set1_feed(&decoder, 0x9Eu, &event) == NUS_PS2_SET1_EVENT);
    assert(event.scan_code == 0x1Eu && event.extended == 0u && event.pressed == 0u);

    assert(nus_ps2_set1_feed(&decoder, 0xE0u, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0x1Du, &event) == NUS_PS2_SET1_EVENT);
    assert(event.scan_code == 0x1Du && event.extended == 1u && event.pressed == 1u);
    assert(nus_ps2_set1_feed(&decoder, 0xE0u, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0x9Du, &event) == NUS_PS2_SET1_EVENT);
    assert(event.scan_code == 0x1Du && event.extended == 1u && event.pressed == 0u);

    event.scan_code = 0x55u;
    event.extended = 0x66u;
    event.pressed = 0x77u;
    assert(nus_ps2_set1_feed(&decoder, 0xE1u, &event) == NUS_PS2_SET1_PENDING);
    assert(event.scan_code == 0x55u && event.extended == 0x66u && event.pressed == 0x77u);
    assert(nus_ps2_set1_feed(&decoder, 0x1Du, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0x45u, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0xE1u, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0x9Du, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0xC5u, &event) == NUS_PS2_SET1_IGNORED);

    /* Invalid scan code clears a stale E0 prefix without changing output. */
    assert(nus_ps2_set1_feed(&decoder, 0xE0u, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0x80u, &event) == NUS_PS2_SET1_INVALID);
    assert(event.scan_code == 0x55u && event.extended == 0x66u && event.pressed == 0x77u);

    /* A malformed Pause sequence is abandoned and the new byte is decoded. */
    assert(nus_ps2_set1_feed(&decoder, 0xE1u, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0x1Du, &event) == NUS_PS2_SET1_PENDING);
    assert(nus_ps2_set1_feed(&decoder, 0x30u, &event) == NUS_PS2_SET1_EVENT);
    assert(event.scan_code == 0x30u && event.extended == 0u && event.pressed == 1u);

    return 0;
}
