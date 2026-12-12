/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "desktop-keyboard-controller-v1.h"
static uint32_t buat(nusantara_arm64_window_manager_v1_t *m,int32_t x) {
 nusantara_arm64_window_config_v1_t cfg={x,80,320u,220u,100u,80u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 uint32_t id=0u;
 assert(nusantara_arm64_window_create_v1(m,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 return id;
}
int main(void) {
 nusantara_arm64_window_manager_v1_t m;
 nusantara_arm64_keyboard_controller_v1_t k;
 const nusantara_arm64_window_v1_t *w;
 uint32_t a,b,c;
 assert(nusantara_arm64_window_manager_init_v1(&m,1024u,768u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_keyboard_controller_init_v1(&k,0u)==NUSANTARA_ARM64_KEYBOARD_OK);
 assert(nusantara_arm64_keyboard_controller_init_v1(0,0u)==NUSANTARA_ARM64_KEYBOARD_INVALID_ARGUMENT);
 a=buat(&m,20);b=buat(&m,80);c=buat(&m,140);
 /* Alt+Tab follows the current stacking/focus order: c -> b -> c. */
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,NUSANTARA_ARM64_KEYBOARD_KEY_DOWN,NUSANTARA_ARM64_KEY_TAB,NUSANTARA_ARM64_MOD_ALT)==NUSANTARA_ARM64_KEYBOARD_OK);
 assert(m.active_id==b&&k.handled_shortcuts==1u);
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,NUSANTARA_ARM64_KEYBOARD_KEY_DOWN,NUSANTARA_ARM64_KEY_TAB,NUSANTARA_ARM64_MOD_ALT)==NUSANTARA_ARM64_KEYBOARD_OK);
 assert(m.active_id==c);
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,NUSANTARA_ARM64_KEYBOARD_KEY_DOWN,NUSANTARA_ARM64_KEY_F4,NUSANTARA_ARM64_MOD_ALT)==NUSANTARA_ARM64_KEYBOARD_OK);
 assert(nusantara_arm64_window_get_v1(&m,c)==0);
 assert(m.active_id==b);
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,NUSANTARA_ARM64_KEYBOARD_KEY_DOWN,NUSANTARA_ARM64_KEY_ARROW_UP,NUSANTARA_ARM64_MOD_SUPER)==NUSANTARA_ARM64_KEYBOARD_OK);
 w=nusantara_arm64_window_get_v1(&m,b);
 assert(w&&w->state==NUSANTARA_ARM64_WINDOW_MAXIMIZED);
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,NUSANTARA_ARM64_KEYBOARD_KEY_DOWN,NUSANTARA_ARM64_KEY_ARROW_DOWN,NUSANTARA_ARM64_MOD_SUPER)==NUSANTARA_ARM64_KEYBOARD_OK);
 w=nusantara_arm64_window_get_v1(&m,b);
 assert(w&&w->state==NUSANTARA_ARM64_WINDOW_NORMAL&&w->x==80&&w->y==80);
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,NUSANTARA_ARM64_KEYBOARD_KEY_DOWN,NUSANTARA_ARM64_KEY_ARROW_DOWN,NUSANTARA_ARM64_MOD_SUPER)==NUSANTARA_ARM64_KEYBOARD_OK);
 w=nusantara_arm64_window_get_v1(&m,b);
 assert(w&&w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED);
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,NUSANTARA_ARM64_KEYBOARD_KEY_UP,NUSANTARA_ARM64_KEY_F4,NUSANTARA_ARM64_MOD_ALT)==NUSANTARA_ARM64_KEYBOARD_OK);
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,(nusantara_arm64_keyboard_event_type_t)99,0u,0u)==NUSANTARA_ARM64_KEYBOARD_INVALID_ARGUMENT);
 assert(nusantara_arm64_keyboard_controller_dispatch_v1(&k,&m,NUSANTARA_ARM64_KEYBOARD_KEY_DOWN,NUSANTARA_ARM64_KEY_TAB,NUSANTARA_ARM64_MOD_ALT)==NUSANTARA_ARM64_KEYBOARD_OK);
 assert(m.active_id==a);
 return 0;
}
