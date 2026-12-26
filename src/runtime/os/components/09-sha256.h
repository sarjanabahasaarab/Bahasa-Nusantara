#ifndef NUSANTARA_COMPONENT_09_SHA256_H
#define NUSANTARA_COMPONENT_09_SHA256_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
 uint32_t state[8];
 uint64_t total_bytes;
 uint8_t buffer[64];
 size_t buffered;
} nus_sha256_context;
void nus_sha256_init(nus_sha256_context *context);
int nus_sha256_update(nus_sha256_context *context,const void *data,size_t length);
int nus_sha256_final(nus_sha256_context *context,uint8_t digest[32]);
#endif
