/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-input-v1.h"
#include "file-manager-scroll-renderer-v1.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_scroll_state_t scroll={0};
 nusantara_arm64_fm_input_event_t event;
 nusantara_arm64_desktop_draw_command_t commands[4];
 size_t i,count=0u;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 for(i=0u;i<24u;i++) {
  char path[64];
  (void)snprintf(path,sizeof(path),"/DOKUMEN/BERKAS-%02u.TXT",(unsigned)i);
  assert(nusantara_arm64_fm_add_entry_v1(&store,path,NUSANTARA_ARM64_FM_FILE,1u)==NUSANTARA_ARM64_FM_OK);
 }
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_init_v1(&interaction,&controller)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_scroll_sync_v1(&scroll,812u,566u,controller.item_count)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(scroll.first_item==0u);
 assert(nusantara_arm64_fm_scroll_apply_v1(&scroll,NUSANTARA_ARM64_FM_SCROLL_PAGE_DOWN)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(scroll.first_item>0u);
 assert(nusantara_arm64_fm_pointer_release_scrolled_v1(&interaction,1024u,704u,
   228,154,0,scroll.first_item,&event)==NUSANTARA_ARM64_FM_OK);
 assert(event.result==NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED);
 assert(event.item_index==scroll.first_item);
 assert(interaction.selected[scroll.first_item]!=0u);
 assert(nusantara_arm64_file_manager_scrollbar_scene_build_v1(&scroll,1024u,672u,
   commands,4u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 assert(count==2u&&commands[0].kind==NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT);
 assert(commands[1].height>0u);
 assert(nusantara_arm64_fm_scroll_sync_v1(&scroll,812u,566u,2u)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(nusantara_arm64_file_manager_scrollbar_scene_build_v1(&scroll,1024u,672u,
   commands,4u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK&&count==0u);
 puts("Fase 292: pemilihan berkas setelah scroll dan renderer scrollbar lulus.");
 return 0;
}
