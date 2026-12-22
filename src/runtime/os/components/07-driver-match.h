#ifndef NUSANTARA_COMPONENT_07_DRIVER_MATCH_H
#define NUSANTARA_COMPONENT_07_DRIVER_MATCH_H
#include <stdint.h>
typedef struct { uint16_t vendor; uint16_t device; uint8_t class_code; uint8_t subclass; } nus_pci_identity;
typedef struct { uint16_t vendor; uint16_t device; uint8_t class_code; uint8_t subclass; uint8_t match_class; } nus_driver_id;
int nus_driver_id_matches(nus_driver_id supported,nus_pci_identity device);
#endif
