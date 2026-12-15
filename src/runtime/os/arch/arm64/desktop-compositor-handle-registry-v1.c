/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-compositor-handle-registry-v1.h"

typedef struct nusantara_arm64_desktop_handle_entry {
    uint32_t handle;
    nusantara_arm64_native_framebuffer_surface_t *surface;
} nusantara_arm64_desktop_handle_entry_t;

static nusantara_arm64_desktop_handle_entry_t
    g_entries[NUSANTARA_ARM64_DESKTOP_HANDLE_REGISTRY_CAPACITY];
static uint32_t g_next_handle = 1u;

static int handle_dipakai(uint32_t handle)
{
    size_t i;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_HANDLE_REGISTRY_CAPACITY; ++i) {
        if (g_entries[i].handle == handle && g_entries[i].surface != 0)
            return 1;
    }
    return 0;
}

static nusantara_arm64_desktop_handle_entry_t *cari_slot_kosong(void)
{
    size_t i;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_HANDLE_REGISTRY_CAPACITY; ++i) {
        if (g_entries[i].surface == 0)
            return &g_entries[i];
    }
    return 0;
}

nusantara_arm64_desktop_handle_status_t
nusantara_arm64_desktop_surface_register_v1(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    uint32_t *out_handle)
{
    nusantara_arm64_desktop_handle_entry_t *slot;
    uint32_t candidate;
    uint64_t attempts;

    if (surface == 0 || out_handle == 0)
        return NUSANTARA_ARM64_DESKTOP_HANDLE_INVALID_ARGUMENT;
    slot = cari_slot_kosong();
    if (slot == 0)
        return NUSANTARA_ARM64_DESKTOP_HANDLE_TABLE_FULL;

    candidate = g_next_handle;
    for (attempts = 0u; attempts < UINT32_MAX; ++attempts) {
        if (candidate == 0u)
            candidate = 1u;
        if (!handle_dipakai(candidate))
            break;
        ++candidate;
    }
    if (attempts == UINT32_MAX)
        return NUSANTARA_ARM64_DESKTOP_HANDLE_TABLE_FULL;

    slot->handle = candidate;
    slot->surface = surface;
    g_next_handle = candidate + 1u;
    if (g_next_handle == 0u)
        g_next_handle = 1u;
    *out_handle = candidate;
    return NUSANTARA_ARM64_DESKTOP_HANDLE_OK;
}

nusantara_arm64_desktop_handle_status_t
nusantara_arm64_desktop_surface_unregister_v1(uint32_t handle)
{
    size_t i;
    if (handle == 0u)
        return NUSANTARA_ARM64_DESKTOP_HANDLE_INVALID_ARGUMENT;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_HANDLE_REGISTRY_CAPACITY; ++i) {
        if (g_entries[i].handle == handle && g_entries[i].surface != 0) {
            g_entries[i].surface = 0;
            g_entries[i].handle = 0u;
            return NUSANTARA_ARM64_DESKTOP_HANDLE_OK;
        }
    }
    return NUSANTARA_ARM64_DESKTOP_HANDLE_NOT_FOUND;
}

nusantara_arm64_desktop_handle_status_t
nusantara_arm64_desktop_execute_wire_handle_v1(
    uint32_t handle,
    const uint8_t *wire_bytes,
    size_t wire_length,
    size_t command_count,
    nusantara_arm64_desktop_bridge_result_t *result)
{
    size_t i;
    if (handle == 0u || result == 0)
        return NUSANTARA_ARM64_DESKTOP_HANDLE_INVALID_ARGUMENT;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_HANDLE_REGISTRY_CAPACITY; ++i) {
        if (g_entries[i].handle == handle && g_entries[i].surface != 0) {
            nusantara_arm64_desktop_bridge_status_t status =
                nusantara_arm64_desktop_compositor_execute_wire_v1(
                    g_entries[i].surface, wire_bytes, wire_length, command_count, result);
            return status == NUSANTARA_ARM64_DESKTOP_BRIDGE_OK
                ? NUSANTARA_ARM64_DESKTOP_HANDLE_OK
                : NUSANTARA_ARM64_DESKTOP_HANDLE_EXECUTION_FAILED;
        }
    }
    return NUSANTARA_ARM64_DESKTOP_HANDLE_NOT_FOUND;
}
