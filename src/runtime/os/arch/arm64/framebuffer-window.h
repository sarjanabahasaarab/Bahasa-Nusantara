/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_H
#define NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_H
#include <stddef.h>
#include <stdint.h>
#define NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_PAGE_SIZE UINT64_C(4096)
#define NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_LIMIT (UINT64_C(1) << 48)
typedef enum nusantara_arm64_framebuffer_window_status {
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_RANGE_ERROR,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_EXHAUSTED,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_STALE_LEASE
} nusantara_arm64_framebuffer_window_status_t;
typedef struct nusantara_arm64_framebuffer_window_entry {
    uint64_t base;
    uint64_t length;
    uint64_t generation;
    int active;
} nusantara_arm64_framebuffer_window_entry_t;
typedef struct nusantara_arm64_framebuffer_window {
    uint64_t base;
    uint64_t length;
    uint64_t next_generation;
    nusantara_arm64_framebuffer_window_entry_t *entries;
    size_t capacity;
} nusantara_arm64_framebuffer_window_t;
typedef struct nusantara_arm64_framebuffer_window_lease {
    uint64_t base;
    uint64_t length;
    uint64_t generation;
    size_t slot;
} nusantara_arm64_framebuffer_window_lease_t;
/*
 * Initialize a caller-owned, page-aligned kernel VA window below 2^48.
 * The caller must choose a range that is reserved in its address-space
 * layout and must serialize allocate/release operations.
 */
nusantara_arm64_framebuffer_window_status_t
nusantara_arm64_framebuffer_window_init(
    nusantara_arm64_framebuffer_window_t *window,
    uint64_t base, uint64_t length,
    nusantara_arm64_framebuffer_window_entry_t *entries,
    size_t capacity);
/* Reserve enough page-aligned VA for byte_length; returns a generation lease. */
nusantara_arm64_framebuffer_window_status_t
nusantara_arm64_framebuffer_window_allocate(
    nusantara_arm64_framebuffer_window_t *window,
    uint64_t byte_length,
    nusantara_arm64_framebuffer_window_lease_t *lease);
/* Release only the exact live lease. This does not unmap page-table entries. */
nusantara_arm64_framebuffer_window_status_t
nusantara_arm64_framebuffer_window_release(
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_lease_t *lease);
#endif
