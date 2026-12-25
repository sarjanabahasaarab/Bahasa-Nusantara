#ifndef NUSANTARA_COMPONENT_11_HID_KEY_H
#define NUSANTARA_COMPONENT_11_HID_KEY_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint8_t modifiers; uint8_t keycode; uint8_t pressed; } nus_hid_key_event;
typedef enum { NUS_HID_KEY_OK=0,NUS_HID_KEY_INVALID=-1,NUS_HID_KEY_EMPTY=-2,NUS_HID_KEY_FULL=-3 } nus_hid_key_status;
typedef struct { nus_hid_key_event *events; size_t capacity; size_t head; size_t count; } nus_hid_key_queue;
/* Accepts non-error keyboard-page usages 0x04..0xE7, including modifiers. */
int nus_hid_key_event_valid(nus_hid_key_event event);
nus_hid_key_status nus_hid_key_queue_init(nus_hid_key_queue *queue,nus_hid_key_event *storage,size_t capacity);
nus_hid_key_status nus_hid_key_queue_push(nus_hid_key_queue *queue,nus_hid_key_event event);
nus_hid_key_status nus_hid_key_queue_pop(nus_hid_key_queue *queue,nus_hid_key_event *event);
size_t nus_hid_key_queue_count(const nus_hid_key_queue *queue);
#endif
