/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_DIALOGS_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_DIALOGS_V1_H
#include "file-manager-actions-v1.h"
#define NUSANTARA_ARM64_FM_DIALOG_TEXT_MAX NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX
typedef enum nusantara_arm64_fm_dialog_status {
 NUSANTARA_ARM64_FM_DIALOG_OK=0,
 NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN,
 NUSANTARA_ARM64_FM_DIALOG_INVALID_NAME,
 NUSANTARA_ARM64_FM_DIALOG_INVALID_DESTINATION,
 NUSANTARA_ARM64_FM_DIALOG_OPERATION_FAILED
} nusantara_arm64_fm_dialog_status_t;
typedef struct nusantara_arm64_fm_dialogs {
 nusantara_arm64_fm_controller_t *controller;
 nusantara_arm64_fm_action_t action;
 size_t source_index;
 char destination_directory[NUSANTARA_ARM64_FM_DIALOG_TEXT_MAX];
 char new_name[NUSANTARA_ARM64_FM_DIALOG_TEXT_MAX];
 int open;
 nusantara_arm64_fm_status_t last_operation_status;
} nusantara_arm64_fm_dialogs_t;
/* Begin one-file COPY/MOVE/RENAME dialog for the controller's current selection. */
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialogs_init_v1(
 nusantara_arm64_fm_dialogs_t *dialogs,nusantara_arm64_fm_controller_t *controller);
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_begin_v1(
 nusantara_arm64_fm_dialogs_t *dialogs,nusantara_arm64_fm_action_t action);
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_set_destination_v1(
 nusantara_arm64_fm_dialogs_t *dialogs,const char *directory);
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_set_name_v1(
 nusantara_arm64_fm_dialogs_t *dialogs,const char *name);
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_confirm_v1(
 nusantara_arm64_fm_dialogs_t *dialogs);
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_cancel_v1(
 nusantara_arm64_fm_dialogs_t *dialogs);
#endif
