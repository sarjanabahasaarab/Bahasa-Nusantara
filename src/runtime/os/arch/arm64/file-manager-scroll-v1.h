/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_SCROLL_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_SCROLL_V1_H
#include "file-manager-grid-v1.h"
typedef struct nusantara_arm64_fm_scroll_state {
 size_t total_items;
 size_t first_item;
 uint32_t columns,visible_rows,total_rows;
 uint32_t viewport_width,viewport_height;
} nusantara_arm64_fm_scroll_state_t;
typedef enum nusantara_arm64_fm_scroll_action {
 NUSANTARA_ARM64_FM_SCROLL_LINE_UP=1,
 NUSANTARA_ARM64_FM_SCROLL_LINE_DOWN,
 NUSANTARA_ARM64_FM_SCROLL_PAGE_UP,
 NUSANTARA_ARM64_FM_SCROLL_PAGE_DOWN,
 NUSANTARA_ARM64_FM_SCROLL_HOME,
 NUSANTARA_ARM64_FM_SCROLL_END
} nusantara_arm64_fm_scroll_action_t;
typedef struct nusantara_arm64_fm_scrollbar {
 int32_t track_x,track_y;
 uint32_t track_height,thumb_y,thumb_height;
 int visible;
} nusantara_arm64_fm_scrollbar_t;
typedef enum nusantara_arm64_fm_scroll_status {
 NUSANTARA_ARM64_FM_SCROLL_OK=0,
 NUSANTARA_ARM64_FM_SCROLL_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_SCROLL_LAYOUT_ERROR
} nusantara_arm64_fm_scroll_status_t;
nusantara_arm64_fm_scroll_status_t nusantara_arm64_fm_scroll_sync_v1(
 nusantara_arm64_fm_scroll_state_t *state,uint32_t viewport_width,
 uint32_t viewport_height,size_t total_items);
nusantara_arm64_fm_scroll_status_t nusantara_arm64_fm_scroll_apply_v1(
 nusantara_arm64_fm_scroll_state_t *state,nusantara_arm64_fm_scroll_action_t action);
nusantara_arm64_fm_scroll_status_t nusantara_arm64_fm_scrollbar_build_v1(
 const nusantara_arm64_fm_scroll_state_t *state,int32_t x,int32_t y,
 uint32_t track_height,nusantara_arm64_fm_scrollbar_t *out);
nusantara_arm64_fm_scroll_status_t nusantara_arm64_fm_scrollbar_drag_v1(
 nusantara_arm64_fm_scroll_state_t *state,uint32_t thumb_top_offset,
 int32_t pointer_y,int32_t track_y,uint32_t track_height);
#endif
