/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_EVENT_BRIDGE_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_EVENT_BRIDGE_V1_H
#include "file-manager-dialog-input-v1.h"
#include "file-manager-input-v1.h"
#include "file-manager-scroll-v1.h"
typedef enum nusantara_arm64_fm_bridge_event_kind {
 NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE=1,
 NUSANTARA_ARM64_FM_BRIDGE_CHARACTER,
 NUSANTARA_ARM64_FM_BRIDGE_BACKSPACE,
 NUSANTARA_ARM64_FM_BRIDGE_ENTER,
 NUSANTARA_ARM64_FM_BRIDGE_ESCAPE
} nusantara_arm64_fm_bridge_event_kind_t;
typedef struct nusantara_arm64_fm_bridge_event {
 nusantara_arm64_fm_bridge_event_kind_t kind;
 int32_t x;
 int32_t y;
 char character;
 int additive;
 size_t first_item;
} nusantara_arm64_fm_bridge_event_t;
typedef enum nusantara_arm64_fm_bridge_result {
 NUSANTARA_ARM64_FM_BRIDGE_IGNORED=0,
 NUSANTARA_ARM64_FM_BRIDGE_SELECTION_CHANGED,
 NUSANTARA_ARM64_FM_BRIDGE_DIALOG_OPENED,
 NUSANTARA_ARM64_FM_BRIDGE_DIALOG_EDITED,
 NUSANTARA_ARM64_FM_BRIDGE_DIALOG_CONFIRMED,
 NUSANTARA_ARM64_FM_BRIDGE_DIALOG_CANCELLED,
 NUSANTARA_ARM64_FM_BRIDGE_DELETE_CONFIRMATION,
 NUSANTARA_ARM64_FM_BRIDGE_DELETE_CANCELLED,
 NUSANTARA_ARM64_FM_BRIDGE_DELETE_COMPLETED
} nusantara_arm64_fm_bridge_result_t;
typedef enum nusantara_arm64_fm_bridge_status {
 NUSANTARA_ARM64_FM_BRIDGE_OK=0,
 NUSANTARA_ARM64_FM_BRIDGE_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_BRIDGE_INPUT_ERROR,
 NUSANTARA_ARM64_FM_BRIDGE_DIALOG_ERROR
} nusantara_arm64_fm_bridge_status_t;
typedef struct nusantara_arm64_fm_event_bridge {
 nusantara_arm64_fm_interaction_t *interaction;
 nusantara_arm64_fm_dialogs_t *dialogs;
 nusantara_arm64_fm_dialog_input_t dialog_input;
 nusantara_arm64_fm_scroll_state_t scroll;
 int scroll_initialized,touch_active,scrollbar_dragging;
 int32_t touch_last_y;
 uint32_t scrollbar_grab_offset;
} nusantara_arm64_fm_event_bridge_t;
nusantara_arm64_fm_bridge_status_t nusantara_arm64_fm_event_bridge_init_v1(
 nusantara_arm64_fm_event_bridge_t *bridge,
 nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_dialogs_t *dialogs);
nusantara_arm64_fm_bridge_status_t nusantara_arm64_fm_event_bridge_dispatch_v1(
 nusantara_arm64_fm_event_bridge_t *bridge,uint32_t screen_width,
 uint32_t screen_height,const nusantara_arm64_fm_bridge_event_t *event,
 nusantara_arm64_fm_bridge_result_t *result);
#endif
