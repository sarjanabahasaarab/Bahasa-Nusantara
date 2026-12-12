/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "desktop-runtime-v1.h"
typedef struct redraw_probe { uint32_t calls,fail,workspace; } redraw_probe_t;
static int redraw(void *context,const nusantara_arm64_window_manager_v1_t *manager,uint32_t workspace) {
 redraw_probe_t *p=(redraw_probe_t *)context;
 assert(manager!=0);++p->calls;p->workspace=workspace;return p->fail==0u;
}
int main(void) {
 nusantara_arm64_desktop_runtime_v1_t runtime;
 nusantara_arm64_desktop_runtime_step_result_v1_t result;
 nusantara_arm64_window_config_v1_t config={40,40,240u,160u,80u,60u,0u,0u,2u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_input_event_v1_t event={NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN,NUSANTARA_ARM64_KEY_ARROW_UP,NUSANTARA_ARM64_MOD_SUPER,0,0};
 redraw_probe_t probe={0u,1u,99u};uint32_t id=0u;
 const nusantara_arm64_window_v1_t *window;
 assert(nusantara_arm64_desktop_runtime_init_v1(&runtime,800u,600u,2u)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(nusantara_arm64_window_create_v1(&runtime.windows,&config,&id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_runtime_enqueue_v1(&runtime,&event)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(nusantara_arm64_desktop_runtime_step_v1(&runtime,8u,redraw,&probe,&result)==NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDER_ERROR);
 assert(result.events_processed==1u&&result.render_attempted==1u&&result.render_succeeded==0u);
 assert(result.input_status==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK&&result.render_status==NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDER_ERROR);
 assert(runtime.redraw_pending==1u&&probe.calls==1u&&probe.workspace==2u);
 window=nusantara_arm64_window_get_v1(&runtime.windows,id);
 assert(window!=0&&window->state==NUSANTARA_ARM64_WINDOW_MAXIMIZED);
 probe.fail=0u;
 assert(nusantara_arm64_desktop_runtime_step_v1(&runtime,8u,redraw,&probe,&result)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(result.events_processed==0u&&result.render_attempted==1u&&result.render_succeeded==1u);
 assert(runtime.redraw_pending==0u&&probe.calls==2u);
 assert(nusantara_arm64_desktop_runtime_step_v1(&runtime,8u,redraw,&probe,&result)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(result.events_processed==0u&&result.render_attempted==0u&&result.render_succeeded==0u&&probe.calls==2u);
 assert(nusantara_arm64_desktop_runtime_step_v1(0,1u,redraw,&probe,&result)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_runtime_step_v1(&runtime,1u,0,&probe,&result)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_runtime_step_v1(&runtime,1u,redraw,&probe,0)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 return 0;
}
