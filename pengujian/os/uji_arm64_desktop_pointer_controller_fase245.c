/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "desktop-pointer-controller-v1.h"
int main(void) {
 nusantara_arm64_window_manager_v1_t m;
 nusantara_arm64_pointer_controller_v1_t p;
 nusantara_arm64_window_config_v1_t cfg={100,100,300u,200u,100u,80u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 uint32_t id=0u;
 const nusantara_arm64_window_v1_t *w;
 assert(nusantara_arm64_window_manager_init_v1(&m,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_pointer_controller_init_v1(&p,0u)==NUSANTARA_ARM64_POINTER_OK);
 assert(nusantara_arm64_pointer_controller_init_v1(0,0u)==NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT);
 assert(nusantara_arm64_window_create_v1(&m,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&p,&m,NUSANTARA_ARM64_POINTER_BUTTON_DOWN,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,130,110)==NUSANTARA_ARM64_POINTER_OK);
 assert(p.captured_window_id==id&&p.left_down==1u);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&p,&m,NUSANTARA_ARM64_POINTER_MOVE,0u,200,180)==NUSANTARA_ARM64_POINTER_OK);
 w=nusantara_arm64_window_get_v1(&m,id);
 assert(w&&w->x==170&&w->y==170);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&p,&m,NUSANTARA_ARM64_POINTER_BUTTON_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,200,180)==NUSANTARA_ARM64_POINTER_OK);
 assert(p.captured_window_id==0u&&p.left_down==0u);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&p,&m,NUSANTARA_ARM64_POINTER_MOVE,0u,300,300)==NUSANTARA_ARM64_POINTER_OK);
 w=nusantara_arm64_window_get_v1(&m,id);
 assert(w&&w->x==170&&w->y==170);
 /* Clicking the client area focuses but does not start a drag. */
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&p,&m,NUSANTARA_ARM64_POINTER_BUTTON_DOWN,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,190,210)==NUSANTARA_ARM64_POINTER_OK);
 assert(p.captured_window_id==0u);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&p,&m,NUSANTARA_ARM64_POINTER_MOVE,0u,250,260)==NUSANTARA_ARM64_POINTER_OK);
 w=nusantara_arm64_window_get_v1(&m,id);
 assert(w&&w->x==170&&w->y==170);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&p,&m,NUSANTARA_ARM64_POINTER_BUTTON_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,250,260)==NUSANTARA_ARM64_POINTER_OK);
 /* Unknown event types are rejected. */
 assert(nusantara_arm64_pointer_controller_dispatch_v1(&p,&m,(nusantara_arm64_pointer_event_type_t)99,0u,0,0)==NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT);
 return 0;
}
