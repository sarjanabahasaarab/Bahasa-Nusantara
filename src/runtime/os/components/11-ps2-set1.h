#ifndef NUSANTARA_COMPONENT_11_PS2_SET1_H
#define NUSANTARA_COMPONENT_11_PS2_SET1_H

#include <stdint.h>

typedef struct {
    uint8_t scan_code;
    uint8_t extended;
    uint8_t pressed;
} nus_ps2_set1_event;

typedef struct {
    uint8_t extended_prefix;
    uint8_t pause_index;
} nus_ps2_set1_decoder;

typedef enum {
    NUS_PS2_SET1_EVENT = 0,
    NUS_PS2_SET1_PENDING = 1,
    NUS_PS2_SET1_IGNORED = 2,
    NUS_PS2_SET1_INVALID = -1
} nus_ps2_set1_status;

/* Set 1 byte-stream decoder only; it performs no port I/O or IRQ handling. */
void nus_ps2_set1_decoder_init(nus_ps2_set1_decoder *decoder);
/* Output is modified only when EVENT is returned. */
nus_ps2_set1_status nus_ps2_set1_feed(
    nus_ps2_set1_decoder *decoder, uint8_t byte, nus_ps2_set1_event *event);

#endif
