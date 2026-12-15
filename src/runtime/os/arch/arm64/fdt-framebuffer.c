/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-framebuffer.h"
#include <stddef.h>
#include <stdint.h>

int nusantara_arm64_fdt_framebuffer_validate(
    const nusantara_arm64_fdt_framebuffer_t *fb,
    uint64_t page_size,
    nusantara_os_memory_extent_t *reservation)
{
    uint64_t bytes_per_pixel = 4u;
    uint64_t minimum_stride, required;
    if (reservation) {
        reservation->base = 0u;
        reservation->length = 0u;
    }
    if (!fb || !reservation || !fb->physical_base ||
        !fb->byte_length || !fb->width || !fb->height || !fb->stride)
        return 0;
    switch (fb->format) {
    case NUSANTARA_ARM64_FDT_FB_A8R8G8B8:
    case NUSANTARA_ARM64_FDT_FB_X8R8G8B8:
    case NUSANTARA_ARM64_FDT_FB_A8B8G8R8:
    case NUSANTARA_ARM64_FDT_FB_X8B8G8R8:
        break;
    default:
        return 0;
    }
    if ((uint64_t)fb->width > UINT64_MAX / bytes_per_pixel)
        return 0;
    minimum_stride = (uint64_t)fb->width * bytes_per_pixel;
    if ((uint64_t)fb->stride < minimum_stride ||
        (uint64_t)fb->stride > UINT64_MAX / fb->height)
        return 0;
    required = (uint64_t)fb->stride * fb->height;
    if (required > fb->byte_length ||
        fb->physical_base > UINT64_MAX - fb->byte_length)
        return 0;
    return nusantara_arm64_framebuffer_reservation_make(
        fb->physical_base, fb->byte_length, page_size, reservation);
}
