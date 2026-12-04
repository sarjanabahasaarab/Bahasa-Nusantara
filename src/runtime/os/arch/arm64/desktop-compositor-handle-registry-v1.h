/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_COMPOSITOR_HANDLE_REGISTRY_V1_H
#define NUSANTARA_ARM64_DESKTOP_COMPOSITOR_HANDLE_REGISTRY_V1_H

#include <stddef.h>
#include <stdint.h>
#include "desktop-compositor-wire-abi-v1.h"

#define NUSANTARA_ARM64_DESKTOP_HANDLE_REGISTRY_CAPACITY 32u
#define NUSANTARA_ARM64_DESKTOP_HANDLE_ABI_VERSION 1u

typedef enum nusantara_arm64_desktop_handle_status {
    NUSANTARA_ARM64_DESKTOP_HANDLE_OK = 0,
    NUSANTARA_ARM64_DESKTOP_HANDLE_INVALID_ARGUMENT,
    NUSANTARA_ARM64_DESKTOP_HANDLE_TABLE_FULL,
    NUSANTARA_ARM64_DESKTOP_HANDLE_NOT_FOUND,
    NUSANTARA_ARM64_DESKTOP_HANDLE_EXECUTION_FAILED
} nusantara_arm64_desktop_handle_status_t;

/*
 * Opaque 32-bit handles bind a live framebuffer surface to the native wire ABI.
 * The caller owns the surface and must keep it alive until unregister succeeds.
 * All registry calls must be serialized by the host; this freestanding module
 * deliberately does not depend on an OS mutex or allocator.
 */
nusantara_arm64_desktop_handle_status_t
nusantara_arm64_desktop_surface_register_v1(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    uint32_t *out_handle);

nusantara_arm64_desktop_handle_status_t
nusantara_arm64_desktop_surface_unregister_v1(uint32_t handle);

nusantara_arm64_desktop_handle_status_t
nusantara_arm64_desktop_execute_wire_handle_v1(
    uint32_t handle,
    const uint8_t *wire_bytes,
    size_t wire_length,
    size_t command_count,
    nusantara_arm64_desktop_bridge_result_t *result);

#endif
