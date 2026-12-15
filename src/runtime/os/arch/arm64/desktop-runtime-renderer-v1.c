/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-runtime-renderer-v1.h"
#include <string.h>

void nusantara_arm64_desktop_runtime_renderer_init_v1(
    nusantara_arm64_desktop_runtime_renderer_v1_t *bridge,
    nusantara_arm64_desktop_session_v1_t *session,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping)
{
    if (bridge == 0)
        return;
    memset(bridge, 0, sizeof(*bridge));
    bridge->session = session;
    bridge->framebuffer = framebuffer;
    bridge->mapping = mapping;
    bridge->last_status = NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
}

int nusantara_arm64_desktop_runtime_renderer_callback_v1(
    void *context,
    const nusantara_arm64_window_manager_v1_t *manager,
    uint32_t workspace)
{
    nusantara_arm64_desktop_runtime_renderer_v1_t *bridge =
        (nusantara_arm64_desktop_runtime_renderer_v1_t *)context;

    if (bridge == 0)
        return 0;
    if (bridge->session == 0 || bridge->framebuffer == 0 ||
        bridge->mapping == 0 || manager == 0) {
        bridge->last_status = NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
        bridge->last_result.commands_processed = 0u;
        bridge->last_result.pixels_written = 0u;
        bridge->last_result.surface_status = NUSANTARA_ARM64_NATIVE_SURFACE_OK;
        return 0;
    }

    bridge->last_status = nusantara_arm64_desktop_window_renderer_render_v1(
        bridge->session, bridge->framebuffer, bridge->mapping, manager,
        workspace, &bridge->last_result);
    return bridge->last_status == NUSANTARA_ARM64_DESKTOP_SESSION_OK;
}
