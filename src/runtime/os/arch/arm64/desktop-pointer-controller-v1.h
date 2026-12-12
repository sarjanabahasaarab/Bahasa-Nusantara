/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_POINTER_CONTROLLER_V1_H
#define NUSANTARA_ARM64_DESKTOP_POINTER_CONTROLLER_V1_H
#include <stdint.h>
#include "desktop-window-manager-v1.h"
#define NUSANTARA_ARM64_POINTER_BUTTON_LEFT 1u
#define NUSANTARA_ARM64_POINTER_TITLEBAR_HEIGHT 24u
typedef enum nusantara_arm64_pointer_event_type {
 NUSANTARA_ARM64_POINTER_MOVE = 1,
 NUSANTARA_ARM64_POINTER_BUTTON_DOWN,
 NUSANTARA_ARM64_POINTER_BUTTON_UP
} nusantara_arm64_pointer_event_type_t;
typedef enum nusantara_arm64_pointer_status {
 NUSANTARA_ARM64_POINTER_OK = 0,
 NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT,
 NUSANTARA_ARM64_POINTER_WINDOW_ERROR
} nusantara_arm64_pointer_status_t;
typedef struct nusantara_arm64_pointer_controller_v1 {
 uint32_t workspace;
 uint32_t captured_window_id;
 uint32_t left_down;
 int32_t drag_offset_x;
 int32_t drag_offset_y;
 int32_t pointer_x;
 int32_t pointer_y;
} nusantara_arm64_pointer_controller_v1_t;
nusantara_arm64_pointer_status_t
nusantara_arm64_pointer_controller_init_v1(
 nusantara_arm64_pointer_controller_v1_t *controller,uint32_t workspace);
nusantara_arm64_pointer_status_t
nusantara_arm64_pointer_controller_dispatch_v1(
 nusantara_arm64_pointer_controller_v1_t *controller,
 nusantara_arm64_window_manager_v1_t *manager,
 nusantara_arm64_pointer_event_type_t event_type,
 uint32_t button,int32_t x,int32_t y);
#endif
