/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_APP_LIFECYCLE_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_APP_LIFECYCLE_V1_H
#include "desktop-start-menu-v1.h"
#include "file-manager-renderer-mount-v1.h"
typedef enum nusantara_arm64_fm_app_lifecycle_status {
 NUSANTARA_ARM64_FM_APP_LIFECYCLE_OK=0,
 NUSANTARA_ARM64_FM_APP_LIFECYCLE_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_APP_LIFECYCLE_LAUNCH_ERROR,
 NUSANTARA_ARM64_FM_APP_LIFECYCLE_WRONG_APPLICATION,
 NUSANTARA_ARM64_FM_APP_LIFECYCLE_MOUNT_ERROR,
 NUSANTARA_ARM64_FM_APP_LIFECYCLE_NOT_OPEN,
 NUSANTARA_ARM64_FM_APP_LIFECYCLE_WINDOW_ERROR,
 NUSANTARA_ARM64_FM_APP_LIFECYCLE_ROLLBACK_ERROR
} nusantara_arm64_fm_app_lifecycle_status_t;
typedef struct nusantara_arm64_fm_app_lifecycle_v1 {
 nusantara_arm64_window_manager_v1_t *windows;
 nusantara_arm64_fm_renderer_mount_v1_t *renderer;
 uint32_t window_id;
 uint32_t workspace;
 int active;
} nusantara_arm64_fm_app_lifecycle_v1_t;
/* Launch/focus the Files app and bind its renderer only after mount validation. */
nusantara_arm64_fm_app_lifecycle_status_t
nusantara_arm64_fm_app_lifecycle_open_v1(
 nusantara_arm64_fm_app_lifecycle_v1_t *,nusantara_arm64_window_manager_v1_t *,
 uint32_t,nusantara_arm64_fm_renderer_mount_v1_t *,nusantara_arm64_fm_boot_state_t *,
 nusantara_arm64_fm_store_t *,nusantara_arm64_fm_controller_t *,
 nusantara_arm64_fm_interaction_t *,nusantara_arm64_fm_scroll_state_t *,uint32_t *);
/* Detach renderer first; close the window only after detach succeeds. */
nusantara_arm64_fm_app_lifecycle_status_t
nusantara_arm64_fm_app_lifecycle_close_v1(nusantara_arm64_fm_app_lifecycle_v1_t *);
#endif
