/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "desktop-runtime-v1.h"
typedef struct redraw_probe { uint32_t calls; uint32_t fail; uint32_t last_workspace; } redraw_probe_t;
static int redraw(void *context,const nusantara_arm64_window_manager_v1_t *manager,uint32_t workspace) {
 redraw_probe_t *p=(redraw_probe_t *)context;
 assert(manager!=0);
 ++p->calls;p->last_workspace=workspace;
 return p->fail==0u;
}
int main(void) {
 nusantara_arm64_desktop_runtime_v1_t r;nusantara_arm64_window_config_v1_t c={40,40,240u,160u,80u,60u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_input_event_v1_t e;const nusantara_arm64_window_v1_t *w;uint32_t id=0u;size_t n=99u;redraw_probe_t probe={0u,1u,99u};
 assert(nusantara_arm64_desktop_runtime_init_v1(&r,800u,600u,0u)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(nusantara_arm64_desktop_runtime_init_v1(0,800u,600u,0u)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_runtime_init_v1(&r,0u,600u,0u)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==1);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==0);
 assert(nusantara_arm64_window_create_v1(&r.windows,&c,&id)==NUSANTARA_ARM64_WINDOW_OK);
 /* Dynamic title changes schedule one redraw through the runtime coordinator. */
 assert(nusantara_arm64_desktop_runtime_set_window_title_v1(&r,id,"DOKUMEN SATU")==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(nusantara_arm64_desktop_runtime_render_pending_v1(&r,0, &probe)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_runtime_render_pending_v1(&r,redraw,&probe)==NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDER_ERROR);
 assert(r.redraw_pending==1u&&probe.calls==1u&&probe.last_workspace==0u);
 probe.fail=0u;
 assert(nusantara_arm64_desktop_runtime_render_pending_v1(&r,redraw,&probe)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(r.redraw_pending==0u&&probe.calls==2u);
 assert(nusantara_arm64_desktop_runtime_render_pending_v1(&r,redraw,&probe)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(probe.calls==2u);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==0);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==0);
 assert(nusantara_arm64_desktop_runtime_set_window_title_v1(&r,id,"DOKUMEN SATU")==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==0);
 assert(nusantara_arm64_desktop_runtime_set_window_title_v1(&r,id,"DOKUMEN DUA")==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==1);
 assert(nusantara_arm64_desktop_runtime_set_window_title_v1(&r,id,"JUDUL\nSALAH")==NUSANTARA_ARM64_DESKTOP_RUNTIME_WINDOW_ERROR);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==0);
 assert(nusantara_arm64_desktop_runtime_set_window_title_v1(&r,999u,"TIDAK ADA")==NUSANTARA_ARM64_DESKTOP_RUNTIME_WINDOW_ERROR);
 assert(nusantara_arm64_desktop_runtime_set_window_title_v1(0,id,"GALAT")==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 e.kind=NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN;e.code=NUSANTARA_ARM64_KEY_ARROW_UP;e.modifiers=NUSANTARA_ARM64_MOD_SUPER;e.x=0;e.y=0;
 assert(nusantara_arm64_desktop_runtime_enqueue_v1(&r,&e)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(nusantara_arm64_desktop_runtime_pump_v1(&r,8u,&n)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
 assert(n==1u&&r.input.count==0u&&r.pump_count==1u&&r.consumed_events==1u);
 w=nusantara_arm64_window_get_v1(&r.windows,id);assert(w&&w->state==NUSANTARA_ARM64_WINDOW_MAXIMIZED);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==1);
 assert(nusantara_arm64_desktop_runtime_take_redraw_v1(&r)==0);
 assert(nusantara_arm64_desktop_runtime_pump_v1(&r,0u,&n)==NUSANTARA_ARM64_DESKTOP_RUNTIME_OK&&n==0u&&r.pump_count==2u);
 assert(nusantara_arm64_desktop_runtime_pump_v1(&r,1u,0)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_runtime_enqueue_v1(0,&e)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_runtime_enqueue_v1(&r,0)==NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT);
 return 0;
}
