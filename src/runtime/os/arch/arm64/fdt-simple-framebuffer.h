/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_SIMPLE_FRAMEBUFFER_H
#define NUSANTARA_ARM64_FDT_SIMPLE_FRAMEBUFFER_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-framebuffer.h"

typedef enum nusantara_arm64_fdt_fb_result {
    NUSANTARA_ARM64_FDT_FB_INVALID = -1,
    NUSANTARA_ARM64_FDT_FB_NOT_FOUND = 0,
    NUSANTARA_ARM64_FDT_FB_VALID = 1
} nusantara_arm64_fdt_fb_result_t;

/* Distinguishes malformed/unsafe metadata from an absent compatible node. */
nusantara_arm64_fdt_fb_result_t nusantara_arm64_fdt_probe_simple_framebuffer(
    const void *blob, size_t available_bytes, uint64_t page_size,
    nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_os_memory_extent_t *reservation);

/* Boolean compatibility wrapper: true only for a valid descriptor. */
int nusantara_arm64_fdt_find_simple_framebuffer(
    const void *blob, size_t available_bytes, uint64_t page_size,
    nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_os_memory_extent_t *reservation);
#endif
