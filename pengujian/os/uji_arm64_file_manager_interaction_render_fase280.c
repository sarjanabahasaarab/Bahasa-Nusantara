/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "file-manager-interaction-renderer-v1.h"
static nusantara_arm64_desktop_draw_command_t commands[256];
int main(void) {
 nusantara_arm64_fm_store_t store;nusantara_arm64_fm_controller_t controller;nusantara_arm64_fm_interaction_t ui;
 size_t count=0u,i;int selection=0,menu=0,dialog=0;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/A.TXT",NUSANTARA_ARM64_FM_FILE,10u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/B.TXT",NUSANTARA_ARM64_FM_FILE,20u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_init_v1(&ui,&controller)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_file_manager_interaction_scene_build_v1(1280u,800u,&ui,commands,256u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK&&count==0u);
 assert(nusantara_arm64_fm_interaction_select_v1(&ui,0u,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_file_manager_interaction_scene_build_v1(1280u,800u,&ui,commands,256u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 for(i=0u;i<count;i++)if(commands[i].red==225u&&commands[i].green==184u&&commands[i].blue==91u)selection=1;
 assert(selection);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_file_manager_interaction_scene_build_v1(1280u,800u,&ui,commands,256u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 for(i=0u;i<count;i++)if(commands[i].width==220u&&commands[i].height==118u)menu=1;
 assert(menu);
 assert(nusantara_arm64_fm_interaction_request_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_file_manager_interaction_scene_build_v1(1280u,800u,&ui,commands,256u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 for(i=0u;i<count;i++)if(commands[i].width==360u&&commands[i].height==156u)dialog=1;
 assert(dialog);
 assert(nusantara_arm64_fm_interaction_cancel_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_file_manager_interaction_scene_build_v1(1280u,800u,&ui,commands,256u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK&&count==0u);
 return 0;
}
