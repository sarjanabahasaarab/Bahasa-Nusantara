/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-input-router-v1.h"
#include <string.h>
nusantara_arm64_desktop_input_status_t
nusantara_arm64_desktop_input_router_init_v1(nusantara_arm64_desktop_input_router_v1_t *r,uint32_t workspace) {
 if(!r)return NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT;
 memset(r,0,sizeof(*r));
 if(nusantara_arm64_pointer_controller_init_v1(&r->pointer,workspace)!=NUSANTARA_ARM64_POINTER_OK||
    nusantara_arm64_keyboard_controller_init_v1(&r->keyboard,workspace)!=NUSANTARA_ARM64_KEYBOARD_OK)
  return NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT;
 return NUSANTARA_ARM64_DESKTOP_INPUT_OK;
}
nusantara_arm64_desktop_input_status_t
nusantara_arm64_desktop_input_set_pointer_up_handler_v1(nusantara_arm64_desktop_input_router_v1_t *r,
 nusantara_arm64_desktop_pointer_up_fn_v1 handler,void *context){
 if(!r)return NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT;
 r->pointer_up_handler=handler;r->pointer_up_context=context;
 return NUSANTARA_ARM64_DESKTOP_INPUT_OK;
}
nusantara_arm64_desktop_input_status_t
nusantara_arm64_desktop_input_set_key_down_handler_v1(nusantara_arm64_desktop_input_router_v1_t *r,
 nusantara_arm64_desktop_key_down_fn_v1 handler,void *context){
 if(!r)return NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT;
 r->key_down_handler=handler;r->key_down_context=context;
 return NUSANTARA_ARM64_DESKTOP_INPUT_OK;
}
static int event_valid(uint32_t k){return k>=NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_MOVE&&k<=NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_END;}
nusantara_arm64_desktop_input_status_t
nusantara_arm64_desktop_input_set_auxiliary_handler_v1(nusantara_arm64_desktop_input_router_v1_t *r,nusantara_arm64_desktop_aux_input_fn_v1 handler,void *context) {
 if(!r)return NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT;
 r->auxiliary_handler=handler;r->auxiliary_context=context;
 return NUSANTARA_ARM64_DESKTOP_INPUT_OK;
}
nusantara_arm64_desktop_input_status_t
nusantara_arm64_desktop_input_enqueue_v1(nusantara_arm64_desktop_input_router_v1_t *r,const nusantara_arm64_desktop_input_event_v1_t *e) {
 if(!r||!e||!event_valid(e->kind))return NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT;
 if(r->count==NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_CAPACITY){if(r->dropped_events!=UINT64_MAX)++r->dropped_events;return NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_FULL;}
 r->events[r->tail]=*e;r->tail=(r->tail+1u)%NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_CAPACITY;++r->count;
 return NUSANTARA_ARM64_DESKTOP_INPUT_OK;
}
nusantara_arm64_desktop_input_status_t
nusantara_arm64_desktop_input_process_one_v1(nusantara_arm64_desktop_input_router_v1_t *r,nusantara_arm64_window_manager_v1_t *m) {
 nusantara_arm64_desktop_input_event_v1_t e;nusantara_arm64_desktop_input_status_t result;
 if(!r||!m)return NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT;
 if(!r->count)return NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_EMPTY;
 e=r->events[r->head];r->head=(r->head+1u)%NUSANTARA_ARM64_DESKTOP_INPUT_QUEUE_CAPACITY;--r->count;
 if(e.kind<=NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP){
  nusantara_arm64_pointer_event_type_t t=e.kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_MOVE?NUSANTARA_ARM64_POINTER_MOVE:
   (e.kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_DOWN?NUSANTARA_ARM64_POINTER_BUTTON_DOWN:NUSANTARA_ARM64_POINTER_BUTTON_UP);
  if(e.kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP&&r->pointer_up_handler&&
     r->pointer_up_handler(e.x,e.y,r->pointer_up_context))result=NUSANTARA_ARM64_DESKTOP_INPUT_OK;
  else result=nusantara_arm64_pointer_controller_dispatch_v1(&r->pointer,m,t,e.code,e.x,e.y)==NUSANTARA_ARM64_POINTER_OK?NUSANTARA_ARM64_DESKTOP_INPUT_OK:NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_ERROR;
 }else if(e.kind==NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN||e.kind==NUSANTARA_ARM64_DESKTOP_INPUT_KEY_UP){
  nusantara_arm64_keyboard_event_type_t t=e.kind==NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN?NUSANTARA_ARM64_KEYBOARD_KEY_DOWN:NUSANTARA_ARM64_KEYBOARD_KEY_UP;
  if(e.kind==NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN&&r->key_down_handler&&
     r->key_down_handler(e.code,e.modifiers,r->key_down_context))result=NUSANTARA_ARM64_DESKTOP_INPUT_OK;
  else result=nusantara_arm64_keyboard_controller_dispatch_v1(&r->keyboard,m,t,e.code,e.modifiers)==NUSANTARA_ARM64_KEYBOARD_OK?NUSANTARA_ARM64_DESKTOP_INPUT_OK:NUSANTARA_ARM64_DESKTOP_INPUT_KEYBOARD_ERROR;
 }else if(r->auxiliary_handler&&r->auxiliary_handler(&e,r->auxiliary_context))result=NUSANTARA_ARM64_DESKTOP_INPUT_OK;
 else result=NUSANTARA_ARM64_DESKTOP_INPUT_OK;
 if(result==NUSANTARA_ARM64_DESKTOP_INPUT_OK){if(r->dispatched_events!=UINT64_MAX)++r->dispatched_events;}
 else if(r->failed_events!=UINT64_MAX)++r->failed_events;
 return result;
}
nusantara_arm64_desktop_input_status_t
nusantara_arm64_desktop_input_process_v1(nusantara_arm64_desktop_input_router_v1_t *r,nusantara_arm64_window_manager_v1_t *m,size_t max,size_t *out) {
 size_t n=0u;if(!r||!m||!out)return NUSANTARA_ARM64_DESKTOP_INPUT_INVALID_ARGUMENT;*out=0u;
 while(n<max&&r->count){nusantara_arm64_desktop_input_status_t s=nusantara_arm64_desktop_input_process_one_v1(r,m);++n;if(s!=NUSANTARA_ARM64_DESKTOP_INPUT_OK){*out=n;return s;}}
 *out=n;return NUSANTARA_ARM64_DESKTOP_INPUT_OK;
}
