#ifndef NUSANTARA_COMPONENT_11_HID_KEY_H
#define NUSANTARA_COMPONENT_11_HID_KEY_H
#include <stdint.h>
typedef struct { uint8_t modifiers; uint8_t keycode; uint8_t pressed; } nus_hid_key_event;
int nus_hid_key_event_valid(nus_hid_key_event event);
#endif
