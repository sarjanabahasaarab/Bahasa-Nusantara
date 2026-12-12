/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "desktop-input-router-v1.h"
static nusantara_arm64_desktop_input_event_v1_t ev(uint32_t k,uint32_t c,uint32_t m,int32_t x,int32_t y){nusantara_arm64_desktop_input_event_v1_t e={k,c,m,x,y};return e;}
int main(void){
 nusantara_arm64_window_manager_v1_t m;nusantara_arm64_desktop_input_router_v1_t r;
 nusantara_arm64_window_config_v1_t cfg={100,100,300u,200u,100u,80u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_input_event_v1_t e;const nusantara_arm64_window_v1_t *w;uint32_t id=0u;size_t i,n=0u;
 assert(nusantara_arm64_window_manager_init_v1(&m,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_input_router_init_v1(&r,0u)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_input_router_init_v1(0,0u)==NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT);
 assert(nusantara_arm64_window_create_v1(&m,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_input_process_one_v1(&r,&m)==NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_EMPTY);
 for(i=0u;i<NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_CAPACITY;i++){e=ev(NUSANTARA_ARM64_DESKTOP_INPUT_KEY_UP,NUSANTARA_ARM64_KEY_TAB,0u,0,0);assert(nusantara_arm64_desktop_input_enqueue_v1(&r,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);}
 assert(r.count==NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_CAPACITY);
 assert(nusantara_arm64_desktop_input_enqueue_v1(&r,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_FULL&&r.dropped_events==1u);
 assert(nusantara_arm64_desktop_input_process_v1(&r,&m,32u,&n)==NUSANTARA_ARM64_DESKTOP_INPUT_OK&&n==32u&&r.count==32u);
 assert(nusantara_arm64_desktop_input_process_v1(&r,&m,64u,&n)==NUSANTARA_ARM64_DESKTOP_INPUT_OK&&n==32u&&r.count==0u&&r.dispatched_events==64u);
 e=ev(NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_DOWN,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0u,130,110);assert(nusantara_arm64_desktop_input_enqueue_v1(&r,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 e=ev(NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_MOVE,0u,0u,210,190);assert(nusantara_arm64_desktop_input_enqueue_v1(&r,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 e=ev(NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0u,210,190);assert(nusantara_arm64_desktop_input_enqueue_v1(&r,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 e=ev(NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN,NUSANTARA_ARM64_KEY_ARROW_UP,NUSANTARA_ARM64_MOD_SUPER,0,0);assert(nusantara_arm64_desktop_input_enqueue_v1(&r,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_input_process_v1(&r,&m,8u,&n)==NUSANTARA_ARM64_DESKTOP_INPUT_OK&&n==4u);
 w=nusantara_arm64_window_get_v1(&m,id);assert(w&&w->x==0&&w->y==0&&w->width==800u&&w->height==600u&&w->state==NUSANTARA_ARM64_WINDOW_MAXIMIZED);
 e=ev(99u,0u,0u,0,0);assert(nusantara_arm64_desktop_input_enqueue_v1(&r,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_input_process_v1(0,&m,1u,&n)==NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_input_process_v1(&r,&m,1u,0)==NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT);
 return 0;
}
