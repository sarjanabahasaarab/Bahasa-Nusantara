/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_SESSION_V1_H
#define NUSANTARA_ARM64_DESKTOP_SESSION_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-compositor-wire-abi-v1.h"

#define NUSANTARA_ARM64_DESKTOP_SESSION_MAGIC UINT32_C(0x4e445331)

typedef enum nusantara_arm64_desktop_session_status {
    NUSANTARA_ARM64_DESKTOP_SESSION_OK = 0,
    NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT,
    NUSANTARA_ARM64_DESKTOP_SESSION_INACTIVE,
    NUSANTARA_ARM64_DESKTOP_SESSION_MAPPING_MISMATCH,
    NUSANTARA_ARM64_DESKTOP_SESSION_WIRE_ERROR
} nusantara_arm64_desktop_session_status_t;

/* Session borrows the boot-owned framebuffer mapping. The owner must retain
 * its mapping lease and serialize all calls until close succeeds. */
typedef struct nusantara_arm64_desktop_session_v1 {
    uint32_t magic;
    uint32_t active;
    nusantara_arm64_native_framebuffer_surface_t surface;
} nusantara_arm64_desktop_session_v1_t;

nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_session_open_v1(
    nusantara_arm64_desktop_session_v1_t *session,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping);

nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_session_submit_v1(
    nusantara_arm64_desktop_session_v1_t *session,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    const uint8_t *wire_bytes, size_t wire_length, size_t command_count,
    nusantara_arm64_desktop_bridge_result_t *result);

/* Closing invalidates the borrowed surface but does not unmap or release the
 * boot-owned mapping lease. */
nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_session_close_v1(
    nusantara_arm64_desktop_session_v1_t *session);
#endif
