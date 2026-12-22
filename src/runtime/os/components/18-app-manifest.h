#ifndef NUSANTARA_COMPONENT_18_APP_MANIFEST_H
#define NUSANTARA_COMPONENT_18_APP_MANIFEST_H
#include <stddef.h>
#include <stdint.h>
typedef struct { const char *identifier; size_t identifier_length; uint32_t abi_major; uint32_t abi_minor; uint64_t requested_capabilities; } nus_app_manifest;
int nus_app_manifest_validate(const nus_app_manifest *manifest);
#endif
