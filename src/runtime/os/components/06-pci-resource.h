#ifndef NUSANTARA_COMPONENT_06_PCI_RESOURCE_H
#define NUSANTARA_COMPONENT_06_PCI_RESOURCE_H
#include <stdint.h>
typedef struct { uint64_t base; uint64_t size; uint8_t is_io; uint8_t is_64bit; } nus_pci_resource;
int nus_pci_resource_valid(nus_pci_resource resource);
int nus_pci_resources_conflict(nus_pci_resource a,nus_pci_resource b);
#endif
