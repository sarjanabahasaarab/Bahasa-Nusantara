/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-session-v1.h"
#include <stddef.h>
#include <stdint.h>

static int framebuffer_cocok(
    const nusantara_arm64_desktop_session_v1_t *session,
    const nusantara_arm64_fdt_framebuffer_t *fb,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping)
{
    if (session == 0 || fb == 0 || mapping == 0 ||
        !mapping->active || mapping->requires_page_table_rebuild ||
        !session->surface.active || mapping->mapping.pixel_virtual == 0u ||
        mapping->mapping.pixel_virtual != (uint64_t)(uintptr_t)session->surface.pixels ||
        mapping->mapping.physical_base != fb->physical_base ||
        mapping->mapping.byte_length < fb->byte_length ||
        mapping->mapping.mapped_length < mapping->mapping.byte_length ||
        session->surface.byte_length != fb->byte_length ||
        session->surface.width != fb->width ||
        session->surface.height != fb->height ||
        session->surface.stride != fb->stride ||
        session->surface.format != fb->format)
        return 0;
    return 1;
}

nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_session_open_v1(
    nusantara_arm64_desktop_session_v1_t *session,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping)
{
    nusantara_arm64_native_surface_status_t status;
    if (session == 0 || framebuffer == 0 || mapping == 0)
        return NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
    session->magic = 0u;
    session->active = 0u;
    session->surface.pixels = 0;
    session->surface.byte_length = 0u;
    session->surface.width = 0u;
    session->surface.height = 0u;
    session->surface.stride = 0u;
    session->surface.format = 0;
    session->surface.active = 0;
    status = nusantara_arm64_native_framebuffer_surface_bind(
        framebuffer, mapping, &session->surface);
    if (status != NUSANTARA_ARM64_NATIVE_SURFACE_OK)
        return NUSANTARA_ARM64_DESKTOP_SESSION_MAPPING_MISMATCH;
    session->magic = NUSANTARA_ARM64_DESKTOP_SESSION_MAGIC;
    session->active = 1u;
    return NUSANTARA_ARM64_DESKTOP_SESSION_OK;
}

nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_session_submit_v1(
    nusantara_arm64_desktop_session_v1_t *session,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    const uint8_t *wire_bytes, size_t wire_length, size_t command_count,
    nusantara_arm64_desktop_bridge_result_t *result)
{
    nusantara_arm64_desktop_bridge_status_t status;
    if (result != 0) {
        result->commands_processed = 0u;
        result->pixels_written = 0u;
        result->surface_status = NUSANTARA_ARM64_NATIVE_SURFACE_OK;
    }
    if (session == 0 || framebuffer == 0 || mapping == 0 || result == 0 ||
        (command_count != 0u && wire_bytes == 0))
        return NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
    if (session->magic != NUSANTARA_ARM64_DESKTOP_SESSION_MAGIC ||
        session->active != 1u)
        return NUSANTARA_ARM64_DESKTOP_SESSION_INACTIVE;
    if (!framebuffer_cocok(session, framebuffer, mapping))
        return NUSANTARA_ARM64_DESKTOP_SESSION_MAPPING_MISMATCH;
    status = nusantara_arm64_desktop_compositor_execute_wire_v1(
        &session->surface, wire_bytes, wire_length, command_count, result);
    return status == NUSANTARA_ARM64_DESKTOP_BRIDGE_OK
        ? NUSANTARA_ARM64_DESKTOP_SESSION_OK
        : NUSANTARA_ARM64_DESKTOP_SESSION_WIRE_ERROR;
}

nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_session_close_v1(
    nusantara_arm64_desktop_session_v1_t *session)
{
    if (session == 0)
        return NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
    if (session->magic != NUSANTARA_ARM64_DESKTOP_SESSION_MAGIC ||
        session->active != 1u)
        return NUSANTARA_ARM64_DESKTOP_SESSION_INACTIVE;
    session->active = 0u;
    session->magic = 0u;
    session->surface.active = 0;
    session->surface.pixels = 0;
    session->surface.byte_length = 0u;
    return NUSANTARA_ARM64_DESKTOP_SESSION_OK;
}
