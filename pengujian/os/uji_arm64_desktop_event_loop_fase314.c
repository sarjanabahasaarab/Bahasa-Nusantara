/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-event-loop-v1.h"
#include "file-manager-renderer-mount-v1.h"
#include <assert.h>
#include <string.h>
/* The event-loop unit test uses an inactive lifecycle; provide the detach seam. */
nusantara_arm64_fm_mount_gate_status_t nusantara_arm64_fm_renderer_mount_close_v1(nusantara_arm64_fm_renderer_mount_v1_t *runtime){(void)runtime;return NUSANTARA_ARM64_FM_MOUNT_GATE_OK;}
int main(void){
 nusantara_arm64_desktop_event_loop_v1_t loop;
 nusantara_arm64_desktop_input_router_v1_t input;
 nusantara_arm64_window_manager_v1_t windows;
 nusantara_arm64_fm_app_lifecycle_v1_t lifecycle;
 nusantara_arm64_desktop_input_event_v1_t event;
 size_t processed=0u;
 memset(&lifecycle,0,sizeof(lifecycle));
 assert(nusantara_arm64_window_manager_init_v1(&windows,1024,768)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_input_router_init_v1(&input,0u)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_event_loop_init_v1(&loop,&input,&windows,&lifecycle)==NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_OK);
 memset(&event,0,sizeof(event));event.kind=NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_MOVE;event.x=30;event.y=40;
 assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_event_loop_step_v1(&loop,1u,&processed)==NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_OK);
 assert(processed==1u&&input.count==0u&&loop.iterations==1u&&input.dispatched_events==1u);
 assert(nusantara_arm64_desktop_event_loop_step_v1(&loop,8u,&processed)==NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_OK);
 assert(processed==0u&&loop.iterations==2u);
 assert(nusantara_arm64_desktop_event_loop_step_v1(&loop,0u,NULL)==NUSANTARA_ARM64_DESKTOP_EVENT_LOOP_INVALID_ARGUMENT);
 return 0;
}
