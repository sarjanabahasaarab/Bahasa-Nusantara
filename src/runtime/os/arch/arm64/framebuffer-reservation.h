/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_RESERVATION_H
#define NUSANTARA_ARM64_FRAMEBUFFER_RESERVATION_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-memory.h"

/* Convert a framebuffer byte range into a page-aligned reservation.
 * Returns 1 on success; on failure output is cleared and returns 0.
 */
int nusantara_arm64_framebuffer_reservation_make(
    uint64_t physical_base, uint64_t byte_length, uint64_t page_size,
    nusantara_os_memory_extent_t *reservation);

/* Append a validated, page-aligned framebuffer extent to caller-owned
 * extra_reservations for nusantara_arm64_fdt_pmm_bootstrap().
 * No array element or count is changed on failure. The PMM bootstrap remains
 * responsible for verifying that the complete extent belongs to RAM.
 */
int nusantara_arm64_framebuffer_reservation_append(
    uint64_t physical_base, uint64_t byte_length, uint64_t page_size,
    nusantara_os_memory_extent_t *extra_reservations,
    size_t capacity, size_t *count);
#endif
