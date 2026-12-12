/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_MOUNT_GATE_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_MOUNT_GATE_V1_H
#include "file-manager-boot-recovery-v1.h"
#include "file-manager-interaction-v1.h"
#include "file-manager-scroll-v1.h"
typedef int (*nusantara_arm64_fm_mount_bind_fn_v1)(
 nusantara_arm64_fm_controller_t *,nusantara_arm64_fm_interaction_t *,
 nusantara_arm64_fm_scroll_state_t *,void *);
typedef enum nusantara_arm64_fm_mount_gate_status {
 NUSANTARA_ARM64_FM_MOUNT_GATE_OK=0,
 NUSANTARA_ARM64_FM_MOUNT_GATE_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_MOUNT_GATE_NOT_MOUNTED,
 NUSANTARA_ARM64_FM_MOUNT_GATE_MODEL_MISMATCH,
 NUSANTARA_ARM64_FM_MOUNT_GATE_BIND_FAILED,
 NUSANTARA_ARM64_FM_MOUNT_GATE_ALREADY_OPEN,
 NUSANTARA_ARM64_FM_MOUNT_GATE_NOT_OPEN
} nusantara_arm64_fm_mount_gate_status_t;
typedef struct nusantara_arm64_fm_mount_gate {
 int active;
 nusantara_arm64_fm_mount_bind_fn_v1 bind;
 void *context;
} nusantara_arm64_fm_mount_gate_t;
/* Opens the UI binding only for the exact metadata store validated at mount. */
nusantara_arm64_fm_mount_gate_status_t nusantara_arm64_fm_mount_gate_open_v1(
 nusantara_arm64_fm_mount_gate_t *,const nusantara_arm64_fm_boot_state_t *,
 nusantara_arm64_fm_store_t *,nusantara_arm64_fm_controller_t *,
 nusantara_arm64_fm_interaction_t *,nusantara_arm64_fm_scroll_state_t *,
 nusantara_arm64_fm_mount_bind_fn_v1,void *);
nusantara_arm64_fm_mount_gate_status_t nusantara_arm64_fm_mount_gate_close_v1(
 nusantara_arm64_fm_mount_gate_t *);
#endif
