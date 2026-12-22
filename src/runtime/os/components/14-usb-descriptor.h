#ifndef NUSANTARA_COMPONENT_14_USB_DESCRIPTOR_H
#define NUSANTARA_COMPONENT_14_USB_DESCRIPTOR_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint8_t length; uint8_t type; const uint8_t *bytes; } nus_usb_descriptor;
int nus_usb_descriptor_read(const uint8_t *buffer,size_t available,nus_usb_descriptor *out);
#endif
