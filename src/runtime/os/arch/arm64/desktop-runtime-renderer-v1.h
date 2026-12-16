/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDERER_V1_H
#define NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDERER_V1_H
#include "desktop-window-renderer-v1.h"
#include "framebuffer-window-map.h"

/* Borrowed boot-owned objects. The owner must keep all three alive and
 * serialize rendering with framebuffer/session teardown. */
typedef struct nusantara_arm64_desktop_runtime_renderer_v1 {
    nusantara_arm64_desktop_session_v1_t *session;
    const nusantara_arm64_fdt_framebuffer_t *framebuffer;
    const nusantara_arm64_framebuffer_window_mapping_t *mapping;
    nusantara_arm64_desktop_session_status_t last_status;
    nusantara_arm64_desktop_bridge_result_t last_result;
} nusantara_arm64_desktop_runtime_renderer_v1_t;

void nusantara_arm64_desktop_runtime_renderer_init_v1(
    nusantara_arm64_desktop_runtime_renderer_v1_t *bridge,
    nusantara_arm64_desktop_session_v1_t *session,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping);

/* Signature-compatible callback for desktop_runtime_render_pending_v1. */
int nusantara_arm64_desktop_runtime_renderer_callback_v1(
    void *context,
    const nusantara_arm64_window_manager_v1_t *manager,
    uint32_t workspace);

#endif
