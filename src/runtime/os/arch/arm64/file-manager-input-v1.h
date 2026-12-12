/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_INPUT_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_INPUT_V1_H
#include "file-manager-interaction-v1.h"
typedef enum nusantara_arm64_fm_input_result {
 NUSANTARA_ARM64_FM_INPUT_NOOP=0,
 NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED,
 NUSANTARA_ARM64_FM_INPUT_ACTION_READY,
 NUSANTARA_ARM64_FM_INPUT_DELETE_CANCELLED,
 NUSANTARA_ARM64_FM_INPUT_DELETE_COMPLETED
} nusantara_arm64_fm_input_result_t;
typedef struct nusantara_arm64_fm_input_event {
 nusantara_arm64_fm_input_result_t result;
 nusantara_arm64_fm_action_t action;
 size_t item_index;
} nusantara_arm64_fm_input_event_t;
nusantara_arm64_fm_status_t nusantara_arm64_fm_pointer_release_scrolled_v1(\n nusantara_arm64_fm_interaction_t *interaction,uint32_t screen_width,\n uint32_t screen_height,int32_t x,int32_t y,int additive,size_t first_item,\n nusantara_arm64_fm_input_event_t *event);\nnusantara_arm64_fm_status_t nusantara_arm64_fm_pointer_release_v1(
 nusantara_arm64_fm_interaction_t *interaction,uint32_t screen_width,
 uint32_t screen_height,int32_t x,int32_t y,int additive,
 nusantara_arm64_fm_input_event_t *event);
#endif
