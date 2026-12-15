/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_OPERATION_COORDINATOR_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_OPERATION_COORDINATOR_V1_H
#include "file-manager-runtime-sync-v1.h"
/* All viewport dimensions are grid-content dimensions. These helpers make
 * mutation/refresh and the required state synchronization one operation. */
nusantara_arm64_fm_status_t nusantara_arm64_fm_coordinator_refresh_v1(
 nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll,uint32_t width,uint32_t height);
nusantara_arm64_fm_status_t nusantara_arm64_fm_coordinator_dispatch_v1(
 nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll,
 nusantara_arm64_fm_action_t action,const char *destination_directory,
 const char *new_name,uint32_t width,uint32_t height);
nusantara_arm64_fm_status_t nusantara_arm64_fm_coordinator_confirm_delete_v1(
 nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll,uint32_t width,uint32_t height);
#endif
