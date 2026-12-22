#ifndef NUSANTARA_COMPONENT_10_FRAMEBUFFER_H
#define NUSANTARA_COMPONENT_10_FRAMEBUFFER_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint64_t address; uint32_t width; uint32_t height; uint32_t pitch; uint8_t bytes_per_pixel; } nus_framebuffer;
int nus_framebuffer_validate(nus_framebuffer fb,size_t mapped_bytes);
#endif
