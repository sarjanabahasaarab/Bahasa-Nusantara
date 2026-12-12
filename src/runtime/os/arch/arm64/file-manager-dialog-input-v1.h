/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_DIALOG_INPUT_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_DIALOG_INPUT_V1_H
#include "file-manager-dialogs-v1.h"
typedef enum nusantara_arm64_fm_dialog_input_kind {
 NUSANTARA_ARM64_FM_DIALOG_POINTER=1,
 NUSANTARA_ARM64_FM_DIALOG_CHARACTER,
 NUSANTARA_ARM64_FM_DIALOG_BACKSPACE,
 NUSANTARA_ARM64_FM_DIALOG_ENTER,
 NUSANTARA_ARM64_FM_DIALOG_ESCAPE
} nusantara_arm64_fm_dialog_input_kind_t;
typedef struct nusantara_arm64_fm_dialog_input_event {
 nusantara_arm64_fm_dialog_input_kind_t kind;
 int32_t x;
 int32_t y;
 char character;
} nusantara_arm64_fm_dialog_input_event_t;
typedef struct nusantara_arm64_fm_dialog_input {
 int field_focused;
} nusantara_arm64_fm_dialog_input_t;
typedef enum nusantara_arm64_fm_dialog_input_result {
 NUSANTARA_ARM64_FM_DIALOG_INPUT_IGNORED=0,
 NUSANTARA_ARM64_FM_DIALOG_INPUT_EDITED,
 NUSANTARA_ARM64_FM_DIALOG_INPUT_CONFIRMED,
 NUSANTARA_ARM64_FM_DIALOG_INPUT_CANCELLED
} nusantara_arm64_fm_dialog_input_result_t;
void nusantara_arm64_fm_dialog_input_init_v1(nusantara_arm64_fm_dialog_input_t *input);
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_input_dispatch_v1(
 nusantara_arm64_fm_dialog_input_t *input,nusantara_arm64_fm_dialogs_t *dialogs,
 uint32_t screen_width,uint32_t screen_height,
 const nusantara_arm64_fm_dialog_input_event_t *event,
 nusantara_arm64_fm_dialog_input_result_t *result);
#endif
