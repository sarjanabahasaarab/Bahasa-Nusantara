/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_SHELL_V1_H
#define NUSANTARA_ARM64_DESKTOP_SHELL_V1_H
#include "desktop-session-v1.h"
nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_shell_render_v1(
    nusantara_arm64_desktop_session_v1_t *session,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    nusantara_arm64_desktop_bridge_result_t *result);
#endif
