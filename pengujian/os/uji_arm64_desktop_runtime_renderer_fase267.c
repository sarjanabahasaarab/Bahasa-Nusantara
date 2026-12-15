/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "desktop-runtime-v1.h"
#include "desktop-runtime-renderer-v1.h"

int main(void)
{
    nusantara_arm64_desktop_runtime_v1_t runtime;
    nusantara_arm64_desktop_runtime_renderer_v1_t bridge;

    assert(nusantara_arm64_desktop_runtime_init_v1(
        &runtime, 800u, 600u, 2u) == NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
    nusantara_arm64_desktop_runtime_renderer_init_v1(
        &bridge, 0, 0, 0);
    assert(bridge.last_status == NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT);

    /* The runtime dispatches to the real renderer adapter. Missing boot-owned
     * framebuffer/session leases fail safely and keep redraw pending. */
    assert(nusantara_arm64_desktop_runtime_render_pending_v1(
        &runtime, nusantara_arm64_desktop_runtime_renderer_callback_v1,
        &bridge) == NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDER_ERROR);
    assert(bridge.last_status == NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT);
    assert(runtime.redraw_pending == 1u);

    /* A consumed redraw is not sent to the renderer a second time. */
    assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&runtime) == 1);
    bridge.last_status = NUSANTARA_ARM64_DESKTOP_SESSION_INACTIVE;
    assert(nusantara_arm64_desktop_runtime_render_pending_v1(
        &runtime, nusantara_arm64_desktop_runtime_renderer_callback_v1,
        &bridge) == NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
    assert(bridge.last_status == NUSANTARA_ARM64_DESKTOP_SESSION_INACTIVE);
    assert(runtime.redraw_pending == 0u);
    return 0;
}
