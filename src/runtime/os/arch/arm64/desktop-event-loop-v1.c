/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-event-loop-v1.h"
#include <string.h>
nusantara_arm64_desktop_event_loop_status_t
nusantara_arm64_desktop_event_loop_init_v1(nusantara_arm64_desktop_event_loop_v1_t *loop,
 nusantara_arm64_desktop_input_router_v1_t *input,nusantara_arm64_window_manager_v1_t *windows,
 nusantara_arm64_fm_app_lifecycle_v1_t *file_manager){
 if(!loop||!input||!windows||!file_manager||!windows->screen_width||!windows->screen_height)
  return NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_INVALID_ARGUMENT;
 memset(loop,0,sizeof(*loop));loop->input=input;loop->windows=windows;
 loop->file_manager=file_manager;return NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_OK;
}
nusantara_arm64_desktop_event_loop_status_t
nusantara_arm64_desktop_event_loop_step_v1(nusantara_arm64_desktop_event_loop_v1_t *loop,
 size_t budget,size_t *processed){
 nusantara_arm64_desktop_input_status_t input_status;
 if(!loop||!loop->input||!loop->windows||!loop->file_manager||!processed)
  return NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_INVALID_ARGUMENT;
 *processed=0u;if(loop->iterations!=UINT64_MAX)++loop->iterations;
 input_status=nusantara_arm64_desktop_input_process_v1(loop->input,loop->windows,budget,processed);
 if(input_status!=NUSANTARA_ARM64_DESKTOP_INPUT_OK&&loop->input_errors!=UINT64_MAX)
  ++loop->input_errors;
 if(loop->file_manager->active){
  const nusantara_arm64_window_v1_t *window=
   nusantara_arm64_window_get_v1(loop->windows,loop->file_manager->window_id);
  if(window==0){
   nusantara_arm64_fm_renderer_mount_v1_t *renderer=loop->file_manager->renderer;
   if(!renderer||nusantara_arm64_fm_renderer_mount_close_v1(renderer)!=NUSANTARA_ARM64_FM_MOUNT_GATE_OK)
    return NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_DETACH_ERROR;
   memset(loop->file_manager,0,sizeof(*loop->file_manager));
   if(loop->orphaned_windows!=UINT64_MAX)++loop->orphaned_windows;
  }
 }
 return input_status==NUSANTARA_ARM64_DESKTOP_INPUT_OK?
  NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_OK:NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_INPUT_ERROR;
}
