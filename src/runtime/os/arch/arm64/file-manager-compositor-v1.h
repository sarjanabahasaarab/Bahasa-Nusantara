/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_COMPOSITOR_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_COMPOSITOR_V1_H
#include "file-manager-grid-view-v1.h"
#include "file-manager-scroll-renderer-v1.h"
/* Appends the dynamic grid and scrollbar after the base window scene.
 * All coordinates remain window-local; the window renderer applies origin. */
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_compositor_append_v1(
 uint32_t window_width,uint32_t content_height,
 const nusantara_arm64_fm_controller_t *controller,
 const nusantara_arm64_fm_interaction_t *interaction,
 const nusantara_arm64_fm_scroll_state_t *scroll,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,
 size_t *inout_count);
#endif
