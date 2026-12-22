#ifndef NUSANTARA_COMPONENT_20_RELEASE_MANIFEST_H
#define NUSANTARA_COMPONENT_20_RELEASE_MANIFEST_H
#include <stddef.h>
#include <stdint.h>
typedef struct { const char *version; size_t version_length; const char *architecture; size_t architecture_length; uint8_t sha256[32]; } nus_release_manifest;
int nus_release_manifest_validate(const nus_release_manifest *manifest);
#endif
