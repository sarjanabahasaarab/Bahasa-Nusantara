/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "desktop-pointer-controller-v1.h"

int main(void) {
 nusantara_arm64_window_manager_v1_t manager;
 nusantara_arm64_pointer_controller_v1_t pointer;
 nusantara_arm64_window_config_v1_t cfg={100,80,300u,200u,160u,100u,500u,400u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 const nusantara_arm64_window_v1_t *w;uint32_t id=0u;
 assert(nusantara_arm64_window_manager_init_v1(&manager,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_pointer_controller_init_v1(&pointer,0u)==NUSANTARA_ARM64_POINTER_OK);
 assert(nusantara_arm64_window_create_v1(&manager,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 /* Grab the bottom-right resize grip and enlarge both dimensions. */
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&pointer,&manager,NUSANTARA_ARM64_POINTER_BUTTON_DOWN,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,398,278)==NUSANTARA_ARM64_POINTER_OK);
 assert(pointer.captured_window_id==id&&pointer.resizing==1u);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&pointer,&manager,NUSANTARA_ARM64_POINTER_MOVE,0u,448,328)==NUSANTARA_ARM64_POINTER_OK);
 w=nusantara_arm64_window_get_v1(&manager,id);assert(w&&w->width==350u&&w->height==250u);
 /* Shrink beyond minimum: dimensions must clamp to the configured minimum. */
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&pointer,&manager,NUSANTARA_ARM64_POINTER_MOVE,0u,0,0)==NUSANTARA_ARM64_POINTER_OK);
 w=nusantara_arm64_window_get_v1(&manager,id);assert(w&&w->width==160u&&w->height==100u);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&pointer,&manager,NUSANTARA_ARM64_POINTER_BUTTON_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0,0)==NUSANTARA_ARM64_POINTER_OK);
 assert(pointer.captured_window_id==0u&&pointer.resizing==0u&&pointer.left_down==0u);
 /* A non-resizable window remains focusable but never enters resize mode. */
 cfg.x=450;cfg.y=100;cfg.width=200u;cfg.height=150u;cfg.flags=0u;
 assert(nusantara_arm64_window_create_v1(&manager,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&pointer,&manager,NUSANTARA_ARM64_POINTER_BUTTON_DOWN,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,649,249)==NUSANTARA_ARM64_POINTER_OK);
 assert(pointer.resizing==0u&&pointer.captured_window_id==0u);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&pointer,&manager,NUSANTARA_ARM64_POINTER_BUTTON_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,649,249)==NUSANTARA_ARM64_POINTER_OK);
 return 0;
}
