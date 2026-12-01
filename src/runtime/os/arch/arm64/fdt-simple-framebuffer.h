/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_SIMPLE_FRAMEBUFFER_H
#define NUSANTARA_ARM64_FDT_SIMPLE_FRAMEBUFFER_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-framebuffer.h"

/* Find one enabled compatible = "simple-framebuffer" node in a validated
 * FDT v17 blob. Exactly one reg tuple is accepted. Output is cleared on error.
 * This only discovers and validates metadata; it does not map or enable HW.
 */
int nusantara_arm64_fdt_find_simple_framebuffer(
    const void *blob, size_t available_bytes, uint64_t page_size,
    nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_os_memory_extent_t *reservation);
#endif
