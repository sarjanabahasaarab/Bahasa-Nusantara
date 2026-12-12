/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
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
 assert(nusantara_arm64_window_set_app_id_v1(&wm,id,NUSANTARA_ARM64_APP_FILES)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_focus_v1(&wm,id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_input_router_init_v1(&router,0u)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/CATATAN.TXT",NUSANTARA_ARM64_FM_FILE,10u)==NUSANTARA_ARM64_FM_OK);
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
 assert(nusantara_arm64_window_set_app_id_v1(&wm,id,NUSANTARA_ARM64_APP_BROWSER)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_file_manager_route_event_v1(&router,&wm,&bridge,&ev,&result)==NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK);
 assert(result.delivered_to_file_manager==0);
 assert(router.dispatched_events==2u);
 return 0;
}
