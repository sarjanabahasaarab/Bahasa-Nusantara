#ifndef NUSANTARA_COMPONENT_01_BOOT_CHAIN_H
#define NUSANTARA_COMPONENT_01_BOOT_CHAIN_H
#include <stddef.h>
#include <stdint.h>
typedef enum { NUS_BOOT_OK=0, NUS_BOOT_INVALID=-1, NUS_BOOT_TRUNCATED=-2, NUS_BOOT_MALFORMED=-3 } nus_boot_status;
typedef struct { uint32_t type; uint32_t size; const uint8_t *payload; size_t payload_size; } nus_boot_tag;
nus_boot_status nus_boot_tag_at(const void *buffer,size_t length,size_t offset,nus_boot_tag *out);
#endif
