/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_RENDERER_MOUNT_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_RENDERER_MOUNT_V1_H
#include "file-manager-mount-gate-v1.h"
typedef struct nusantara_arm64_fm_renderer_mount_v1 {
 nusantara_arm64_fm_mount_gate_t gate;
 nusantara_arm64_fm_boot_state_t *boot;
 nusantara_arm64_fm_store_t *store;
 nusantara_arm64_fm_controller_t *controller;
 nusantara_arm64_fm_interaction_t *interaction;
 nusantara_arm64_fm_scroll_state_t *scroll;
} nusantara_arm64_fm_renderer_mount_v1_t;
/* Bind the recovered volume models to the desktop window renderer. */
nusantara_arm64_fm_mount_gate_status_t
nusantara_arm64_fm_renderer_mount_open_v1(
 nusantara_arm64_fm_renderer_mount_v1_t *,
 nusantara_arm64_fm_boot_state_t *,nusantara_arm64_fm_store_t *,
 nusantara_arm64_fm_controller_t *,nusantara_arm64_fm_interaction_t *,
 nusantara_arm64_fm_scroll_state_t *);
nusantara_arm64_fm_mount_gate_status_t
nusantara_arm64_fm_renderer_mount_close_v1(nusantara_arm64_fm_renderer_mount_v1_t *);
#endif
