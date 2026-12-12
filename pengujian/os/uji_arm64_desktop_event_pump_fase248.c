/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "desktop-event-pump-v1.h"
typedef struct redraw_probe { uint32_t calls; uint32_t fail; uint32_t last_active; } redraw_probe_t;
static int redraw(void *context,const nusantara_arm64_window_manager_v1_t *m,uint32_t workspace) {
 redraw_probe_t *p=(redraw_probe_t *)context;
 assert(m!=0&&workspace==0u);
 ++p->calls;p->last_active=m->active_id;
 return p->fail==0u;
}
static uint32_t make_window(nusantara_arm64_window_manager_v1_t *m,int32_t x) {
 nusantara_arm64_window_config_v1_t c={x,60,300u,200u,80u,60u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 uint32_t id=0u;
 assert(nusantara_arm64_window_create_v1(m,&c,&id)==NUSANTARA_ARM64_WINDOW_OK);
 return id;
}
int main(void) {
 nusantara_arm64_window_manager_v1_t m;
 nusantara_arm64_desktop_input_router_v1_t router;
 nusantara_arm64_desktop_input_event_v1_t e={NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN,NUSANTARA_ARM64_KEY_TAB,NUSANTARA_ARM64_MOD_ALT,0,0};
 nusantara_arm64_desktop_event_pump_result_v1_t out;
 redraw_probe_t probe={0u,0u,0u};
 uint32_t a,b,c;
 assert(nusantara_arm64_window_manager_init_v1(&m,1024u,768u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_input_router_init_v1(&router,0u)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 a=make_window(&m,20);b=make_window(&m,80);c=make_window(&m,140);
 assert(m.active_id==c);
 assert(nusantara_arm64_desktop_event_pump_run_once_v1(&router,&m,4u,redraw,&probe,&out)==NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_OK);
 assert(out.events_processed==0u&&out.redraw_pending==0u&&probe.calls==0u);
 assert(nusantara_arm64_desktop_input_enqueue_v1(&router,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_event_pump_run_once_v1(&router,&m,1u,redraw,&probe,&out)==NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_OK);
 assert(out.events_processed==1u&&out.render_attempted==1u&&out.render_succeeded==1u);
 assert(out.redraw_pending==0u&&probe.calls==1u&&probe.last_active==b);
 e.code=NUSANTARA_ARM64_KEY_F4;
 assert(nusantara_arm64_desktop_input_enqueue_v1(&router,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_event_pump_run_once_v1(&router,&m,1u,0,0,&out)==NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_OK);
 assert(out.events_processed==1u&&out.redraw_pending==1u&&m.active_id==a);
 probe.fail=1u;
 e.code=NUSANTARA_ARM64_KEY_ARROW_UP;e.modifiers=NUSANTARA_ARM64_MOD_SUPER;
 assert(nusantara_arm64_desktop_input_enqueue_v1(&router,&e)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_event_pump_run_once_v1(&router,&m,1u,redraw,&probe,&out)==NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_RENDER_ERROR);
 assert(out.render_attempted==1u&&out.render_succeeded==0u&&out.redraw_pending==1u);
 assert(nusantara_arm64_desktop_event_pump_run_once_v1(0,&m,1u,redraw,&probe,&out)==NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_event_pump_run_once_v1(&router,&m,0u,redraw,&probe,&out)==NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_INVALID_ARGUMENT);
 assert(a!=b&&b!=c);
 return 0;
}
