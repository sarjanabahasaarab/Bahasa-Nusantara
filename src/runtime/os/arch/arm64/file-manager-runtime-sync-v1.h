/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_RUNTIME_SYNC_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_RUNTIME_SYNC_V1_H
#include "file-manager-actions-v1.h"
#include "file-manager-interaction-v1.h"
#include "file-manager-scroll-v1.h"
/* Synchronize selection and scroll bounds after controller refresh or mutation.
 * viewport dimensions are the grid viewport dimensions, not the full window. */
nusantara_arm64_fm_status_t nusantara_arm64_fm_runtime_sync_v1(
 nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll,
 uint32_t viewport_width,uint32_t viewport_height);
#endif
