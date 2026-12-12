/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-event-pump-v1.h"
nusantara_arm64_desktop_event_pump_status_t
nusantara_arm64_desktop_event_pump_run_once_v1(
 nusantara_arm64_desktop_input_router_v1_t *router,
 nusantara_arm64_window_manager_v1_t *manager,size_t event_budget,
 nusantara_arm64_desktop_redraw_fn_v1 redraw,void *redraw_context,
 nusantara_arm64_desktop_event_pump_result_v1_t *result) {
 size_t processed=0u;
 nusantara_arm64_desktop_input_status_t input_status;
 if(!result)return NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_INVALID_ARGUMENT;
 result->events_processed=0u;
 result->redraw_pending=0u;
 result->render_attempted=0u;
 result->render_succeeded=0u;
 result->input_status=NUSANTARA_ARM64_DESKTOP_INPUT_OK;
 if(!router||!manager||event_budget==0u)
  return NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_INVALID_ARGUMENT;
 input_status=nusantara_arm64_desktop_input_process_v1(
  router,manager,event_budget,&processed);
 result->events_processed=processed;
 result->input_status=input_status;
 if(processed!=0u)result->redraw_pending=1u;
 if(input_status!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)
  return NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_INPUT_ERROR;
 if(result->redraw_pending&&redraw!=0) {
  result->render_attempted=1u;
  if(!redraw(redraw_context,manager,router->keyboard.workspace))
   return NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_RENDER_ERROR;
  result->render_succeeded=1u;
  result->redraw_pending=0u;
 }
 return NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_OK;
}
