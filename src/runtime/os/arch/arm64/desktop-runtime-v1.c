/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-runtime-v1.h"
#include <string.h>
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_init_v1(nusantara_arm64_desktop_runtime_v1_t *r,uint32_t w,uint32_t h,uint32_t workspace) {
 if(!r||!w||!h)return NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT;
 memset(r,0,sizeof(*r));
 if(nusantara_arm64_window_manager_init_v1(&r->windows,w,h)!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_DESKTOP_RUNTIME_WINDOW_ERROR;
 if(nusantara_arm64_desktop_input_router_init_v1(&r->input,workspace)!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)return NUSANTARA_ARM64_DESKTOP_RUNTIME_INPUT_ERROR;
 r->redraw_pending=1u;return NUSANTARA_ARM64_DESKTOP_RUNTIME_OK;
}
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_set_window_title_v1(nusantara_arm64_desktop_runtime_v1_t *r,uint32_t id,const char *title) {
 uint32_t before=0u,after=0u;
 if(!r||!title)return NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT;
 if(nusantara_arm64_window_get_title_revision_v1(&r->windows,id,&before)!=NUSANTARA_ARM64_WINDOW_OK)
  return NUSANTARA_ARM64_DESKTOP_RUNTIME_WINDOW_ERROR;
 if(nusantara_arm64_window_set_title_v1(&r->windows,id,title)!=NUSANTARA_ARM64_WINDOW_OK)
  return NUSANTARA_ARM64_DESKTOP_RUNTIME_WINDOW_ERROR;
 if(nusantara_arm64_window_get_title_revision_v1(&r->windows,id,&after)!=NUSANTARA_ARM64_WINDOW_OK)
  return NUSANTARA_ARM64_DESKTOP_RUNTIME_WINDOW_ERROR;
 if(after!=before)r->redraw_pending=1u;
 return NUSANTARA_ARM64_DESKTOP_RUNTIME_OK;
}
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_enqueue_v1(nusantara_arm64_desktop_runtime_v1_t *r,const nusantara_arm64_desktop_input_event_v1_t *e) {
 if(!r||!e)return NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT;
 return nusantara_arm64_desktop_input_enqueue_v1(&r->input,e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK?NUSANTARA_ARM64_DESKTOP_RUNTIME_OK:NUSANTARA_ARM64_DESKTOP_RUNTIME_INPUT_ERROR;
}
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_pump_v1(nusantara_arm64_desktop_runtime_v1_t *r,size_t max,size_t *out) {
 nusantara_arm64_desktop_input_status_t s;size_t n=0u;
 if(!r||!out)return NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT;
 *out=0u;if(r->pump_count!=UINT64_MAX)++r->pump_count;
 s=nusantara_arm64_desktop_input_process_v1(&r->input,&r->windows,max,&n);*out=n;
 if(UINT64_MAX-r->consumed_events<n)r->consumed_events=UINT64_MAX;else r->consumed_events+=n;
 if(n)r->redraw_pending=1u;
 return s==NUSANTARA_ARM64_DESKTOP_INPUT_OK?NUSANTARA_ARM64_DESKTOP_RUNTIME_OK:NUSANTARA_ARM64_DESKTOP_RUNTIME_INPUT_ERROR;
}
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_render_pending_v1(nusantara_arm64_desktop_runtime_v1_t *r,nusantara_arm64_desktop_runtime_redraw_fn_v1 redraw,void *context) {
 if(!r||!redraw)return NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT;
 if(!r->redraw_pending)return NUSANTARA_ARM64_DESKTOP_RUNTIME_OK;
 if(!redraw(context,&r->windows,r->input.keyboard.workspace))
  return NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDER_ERROR;
 r->redraw_pending=0u;
 return NUSANTARA_ARM64_DESKTOP_RUNTIME_OK;
}
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_step_v1(
 nusantara_arm64_desktop_runtime_v1_t *r,size_t budget,
 nusantara_arm64_desktop_runtime_redraw_fn_v1 redraw,void *context,
 nusantara_arm64_desktop_runtime_step_result_v1_t *result)
{
 nusantara_arm64_desktop_runtime_status_t input_status,render_status;
 if(!r||!redraw||!result)
  return NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT;
 memset(result,0,sizeof(*result));
 result->input_status=NUSANTARA_ARM64_DESKTOP_RUNTIME_OK;
 result->render_status=NUSANTARA_ARM64_DESKTOP_RUNTIME_OK;
 input_status=nusantara_arm64_desktop_runtime_pump_v1(r,budget,
     &result->events_processed);
 result->input_status=input_status;
 if(input_status==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT)
  return input_status;
 if(r->redraw_pending) {
  result->render_attempted=1u;
  render_status=nusantara_arm64_desktop_runtime_render_pending_v1(
      r,redraw,context);
  result->render_status=render_status;
  if(render_status==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK)
   result->render_succeeded=1u;
 }
 if(result->render_status!=NUSANTARA_ARM64_DESKTOP_RUNTIME_OK)
  return result->render_status;
 return input_status;
}
int nusantara_arm64_desktop_runtime_take_redraw_v1(nusantara_arm64_desktop_runtime_v1_t *r) {
 if(!r||!r->redraw_pending)return 0;
 r->redraw_pending=0u;
 return 1;
}
