#include "11-ps2-set1.h"

static const uint8_t pause_tail[5] = {0x1Du, 0x45u, 0xE1u, 0x9Du, 0xC5u};

void nus_ps2_set1_decoder_init(nus_ps2_set1_decoder *decoder) {
    if (decoder == 0) return;
    decoder->extended_prefix = 0u;
    decoder->pause_index = 0u;
}

nus_ps2_set1_status nus_ps2_set1_feed(
    nus_ps2_set1_decoder *decoder, uint8_t byte, nus_ps2_set1_event *event) {
    uint8_t code;
    uint8_t extended;

    if (decoder == 0 || event == 0 ||
        decoder->extended_prefix > 1u || decoder->pause_index > 5u)
        return NUS_PS2_SET1_INVALID;

    if (decoder->pause_index != 0u) {
        if (byte == pause_tail[decoder->pause_index - 1u]) {
            decoder->pause_index++;
            if (decoder->pause_index == 6u) {
                decoder->pause_index = 0u;
                return NUS_PS2_SET1_IGNORED;
            }
            return NUS_PS2_SET1_PENDING;
        }
        /* A malformed Pause sequence is discarded; reprocess this byte. */
        decoder->pause_index = 0u;
    }

    if (byte == 0xE1u) {
        decoder->extended_prefix = 0u;
        decoder->pause_index = 1u;
        return NUS_PS2_SET1_PENDING;
    }
    if (byte == 0xE0u) {
        decoder->extended_prefix = 1u;
        return NUS_PS2_SET1_PENDING;
    }

    code = (uint8_t)(byte & 0x7Fu);
    if (code == 0u) {
        decoder->extended_prefix = 0u;
        return NUS_PS2_SET1_INVALID;
    }

    extended = decoder->extended_prefix;
    decoder->extended_prefix = 0u;
    event->scan_code = code;
    event->extended = extended;
    event->pressed = (uint8_t)((byte & 0x80u) == 0u);
    return NUS_PS2_SET1_EVENT;
}
