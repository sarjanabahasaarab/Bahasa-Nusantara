#ifndef NUSANTARA_COMPONENT_14_USB_DESCRIPTOR_H
#define NUSANTARA_COMPONENT_14_USB_DESCRIPTOR_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint8_t length; uint8_t type; const uint8_t *bytes; } nus_usb_descriptor;
int nus_usb_descriptor_read(const uint8_t *buffer,size_t available,nus_usb_descriptor *out);
/* Validate core USB Device, Configuration, String, Interface and Endpoint descriptors. */
int nus_usb_descriptor_standard_validate(const nus_usb_descriptor *descriptor);
/* Validate a complete concatenated descriptor sequence; count changes only on success. */
int nus_usb_descriptor_chain_validate(const uint8_t *buffer,size_t available,size_t *descriptor_count);
#endif
