/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_FRAMEBUFFER_H
#define NUSANTARA_ARM64_FDT_FRAMEBUFFER_H
#include <stdint.h>
#include "framebuffer-reservation.h"

typedef enum nusantara_arm64_fdt_fb_format {
    NUSANTARA_ARM64_FDT_FB_A8R8G8B8 = 1,
    NUSANTARA_ARM64_FDT_FB_X8R8G8B8,
    NUSANTARA_ARM64_FDT_FB_A8B8G8R8,
    NUSANTARA_ARM64_FDT_FB_X8B8G8R8
} nusantara_arm64_fdt_fb_format_t;

typedef struct nusantara_arm64_fdt_framebuffer {
    uint64_t physical_base;
    uint64_t byte_length;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
    nusantara_arm64_fdt_fb_format_t format;
} nusantara_arm64_fdt_framebuffer_t;

/* Validate a decoded simple-framebuffer descriptor and produce the
 * page-aligned PMM reservation. This routine does not parse DTB tokens,
 * map the device, or assume that the framebuffer is RAM-backed. */
int nusantara_arm64_fdt_framebuffer_validate(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    uint64_t page_size,
    nusantara_os_memory_extent_t *reservation);
#endif
