/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdio.h>
#include "desktop-file-manager-events-v1.h"
int main(void) {
 nusantara_arm64_window_manager_v1_t wm;
 nusantara_arm64_window_config_v1_t cfg={.x=16,.y=36,.width=900,.height=600,
  .min_width=640,.min_height=480,.workspace=0,.flags=NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_input_router_v1_t router;
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_dialogs_t dialogs;
 nusantara_arm64_fm_event_bridge_t bridge;
 nusantara_arm64_desktop_input_event_v1_t ev;
 nusantara_arm64_desktop_fm_route_result_t result;
 uint32_t id;
 assert(nusantara_arm64_window_manager_init_v1(&wm,1280u,800u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&wm,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 wm.windows[0].app_id=NUSANTARA_ARM64_APP_FILES;
 assert(nusantara_arm64_window_focus_v1(&wm,id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_input_router_init_v1(&router,0u)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/CATATAN.TXT",NUSANTARA_ARM64_FM_FILE,10u)==NUSANTARA_ARM64_FM_OK);
 { size_t i; for(i=0u;i<20u;i++) { char path[64]; (void)snprintf(path,sizeof(path),"/DOKUMEN/ITEM-%02u.TXT",(unsigned)i); assert(nusantara_arm64_fm_add_entry_v1(&store,path,NUSANTARA_ARM64_FM_FILE,1u)==NUSANTARA_ARM64_FM_OK); } }
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_init_v1(&interaction,&controller)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialogs_init_v1(&dialogs,&controller)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_event_bridge_init_v1(&bridge,&interaction,&dialogs)==NUSANTARA_ARM64_FM_BRIDGE_OK);
 /* Keyboard is delivered only to the active File Manager application. */
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN,0x04u,0u,0,0};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==1);
 assert(result.file_manager_result==NUSANTARA_ARM64_FM_BRIDGE_IGNORED);
 /* A non-File-Manager active window must not receive the File Manager event. */
 wm.windows[0].app_id=NUSANTARA_ARM64_APP_BROWSER;
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==0);
 assert(router.dispatched_events==2u);
 /* Click in the title bar is deliberately not sent to File Manager. */
 wm.windows[0].app_id=NUSANTARA_ARM64_APP_FILES;
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0,266,80};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==0);
 /* Local content point (250,180) maps through the window origin and 32px title bar. */
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0,266,248};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==1);
 assert(interaction.selection_count==1u);
 assert(nusantara_arm64_fm_interaction_clear_selection_v1(&interaction)==NUSANTARA_ARM64_FM_OK);
 /* Wheel scroll advances one row and touch swipe advances two rows. */
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_WHEEL,1u,0u,300,300};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==1&&bridge.scroll.first_item>0u);
 { size_t wheel_first=bridge.scroll.first_item;
   ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_START,0u,0u,300,400};
   assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
   ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_MOVE,0u,0u,300,160};
   assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
   assert(bridge.scroll.first_item>wheel_first);
   ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_END,0u,0u,300,160};
   assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 }
 /* Click the first visible tile after scrolling; it maps to the real VFS index. */
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0u,244,222};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==1&&interaction.selection_count==1u);
 assert(interaction.selected[bridge.scroll.first_item]!=0u);
 assert(nusantara_arm64_fm_interaction_clear_selection_v1(&interaction)==NUSANTARA_ARM64_FM_OK);
 /* Drag the visible scrollbar thumb to return toward the top of the list. */
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_DOWN,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0u,898,468};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(bridge.scrollbar_dragging==1);
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_MOVE,0u,0u,898,268};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(bridge.scroll.first_item<12u);
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0u,898,268};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(bridge.scrollbar_dragging==0);
 /* Moving the window changes screen coordinates, not local hit-test geometry. */
 assert(nusantara_arm64_window_move_v1(&wm,id,200,100)==NUSANTARA_ARM64_WINDOW_OK);
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0,450,312};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==1);
 assert(interaction.selection_count==1u);
 /* Resizing preserves the same client-relative point mapping. */
 assert(nusantara_arm64_window_resize_v1(&wm,id,1000u,650u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_fm_interaction_clear_selection_v1(&interaction)==NUSANTARA_ARM64_FM_OK);
 ev=(nusantara_arm64_desktop_input_event_v1_t){NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0,450,312};
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==1);
 assert(interaction.selection_count==1u);
 return 0;
}
