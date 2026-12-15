/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_KEYBOARD_CONTROLLER_V1_H
#define NUSANTARA_ARM64_DESKTOP_KEYBOARD_CONTROLLER_V1_H
#include <stdint.h>
#include "desktop-window-manager-v1.h"
/* USB HID keyboard usage IDs. */
#define NUSANTARA_ARM64_KEY_ESCAPE 0x29u
#define NUSANTARA_ARM64_KEY_TAB 0x2bu
#define NUSANTARA_ARM64_KEY_F4 0x3du
#define NUSANTARA_ARM64_KEY_ARROW_DOWN 0x51u
#define NUSANTARA_ARM64_KEY_ARROW_UP 0x52u
#define NUSANTARA_ARM64_MOD_ALT (1u << 0)
#define NUSANTARA_ARM64_MOD_SUPER (1u << 1)
#define NUSANTARA_ARM64_MOD_SHIFT (1u << 2)
typedef enum nusantara_arm64_keyboard_event_type {
 NUSANTARA_ARM64_KEYBOARD_KEY_DOWN = 1,
 NUSANTARA_ARM64_KEYBOARD_KEY_UP = 2
} nusantara_arm64_keyboard_event_type_t;
typedef enum nusantara_arm64_keyboard_status {
 NUSANTARA_ARM64_KEYBOARD_OK = 0,
 NUSANTARA_ARM64_KEYBOARD_INVALID_ARGUMENT,
 NUSANTARA_ARM64_KEYBOARD_WINDOW_ERROR
} nusantara_arm64_keyboard_status_t;
typedef struct nusantara_arm64_keyboard_controller_v1 {
 uint32_t workspace;
 uint32_t last_key;
 uint32_t handled_shortcuts;
} nusantara_arm64_keyboard_controller_v1_t;
nusantara_arm64_keyboard_status_t
nusantara_arm64_keyboard_controller_init_v1(
 nusantara_arm64_keyboard_controller_v1_t *controller,uint32_t workspace);
nusantara_arm64_keyboard_status_t
nusantara_arm64_keyboard_controller_dispatch_v1(
 nusantara_arm64_keyboard_controller_v1_t *controller,
 nusantara_arm64_window_manager_v1_t *manager,
 nusantara_arm64_keyboard_event_type_t event_type,
 uint32_t key,uint32_t modifiers);
#endif
