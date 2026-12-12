/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-grid-view-v1.h"
#include "file-manager-input-v1.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_input_event_t event;
 nusantara_arm64_desktop_draw_command_t commands[512];
 size_t i,count=0u;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 for(i=0u;i<12u;i++) {
  char path[64];
  (void)snprintf(path,sizeof(path),"/DOKUMEN/BERKAS-%02u.TXT",(unsigned)i);
  assert(nusantara_arm64_fm_add_entry_v1(&store,path,NUSANTARA_ARM64_FM_FILE,100u+i)==NUSANTARA_ARM64_FM_OK);
 }
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(controller.item_count==12u);
 assert(nusantara_arm64_fm_interaction_init_v1(&interaction,&controller)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_file_manager_grid_scene_build_v1(1024u,736u,&controller,&interaction,0u,
   commands,512u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 assert(count>0u);
 /* Four columns in this viewport: item 7 is row 1, column 3. */
 assert(nusantara_arm64_fm_pointer_release_v1(&interaction,1024u,736u,710,276,0,&event)==NUSANTARA_ARM64_FM_OK);
 assert(event.result==NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED&&event.item_index==7u);
 assert(interaction.selected[7u]!=0u);
 assert(nusantara_arm64_file_manager_grid_scene_build_v1(1024u,736u,&controller,&interaction,0u,
   commands,512u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 assert(count>0u);
 /* Item 11 is visible and remains addressable beyond the old six-tile limit. */
 assert(nusantara_arm64_fm_pointer_release_v1(&interaction,1024u,736u,390,420,0,&event)==NUSANTARA_ARM64_FM_OK);
 assert(event.result==NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED&&event.item_index==11u);
 puts("Fase 290: grid tampilan dan input dinamis lulus.");
 return 0;
}
