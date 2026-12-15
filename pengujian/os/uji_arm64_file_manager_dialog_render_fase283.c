/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "file-manager-dialog-renderer-v1.h"
static nusantara_arm64_desktop_draw_command_t commands[512];
int main(void) {
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_dialogs_t dialogs;
 size_t count=0u,i;int panel=0u,source=0u,action=0u;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/ARSIP",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/CATATAN.TXT",NUSANTARA_ARM64_FM_FILE,12u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_select_v1(&controller,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialogs_init_v1(&dialogs,&controller)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_file_manager_dialog_scene_build_v1(1280u,800u,&dialogs,commands,512u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK&&count==0u);
 assert(nusantara_arm64_fm_dialog_begin_v1(&dialogs,NUSANTARA_ARM64_FM_ACTION_COPY)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_set_destination_v1(&dialogs,"/ARSIP")==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_file_manager_dialog_scene_build_v1(1280u,800u,&dialogs,commands,512u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 for(i=0u;i<count;i++) {
  if(commands[i].width==520u&&commands[i].height==280u)panel=1;
  if(commands[i].kind==NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT&&commands[i].red==245u&&commands[i].green==248u)source=1;
  if(commands[i].width==120u&&commands[i].height==38u)action=1;
 }
 assert(panel&&source&&action&&count>0u);
 assert(nusantara_arm64_fm_dialog_cancel_v1(&dialogs)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_file_manager_dialog_scene_build_v1(1280u,800u,&dialogs,commands,512u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK&&count==0u);
 assert(nusantara_arm64_fm_dialog_begin_v1(&dialogs,NUSANTARA_ARM64_FM_ACTION_RENAME)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_set_name_v1(&dialogs,"CATATAN-BARU.TXT")==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_file_manager_dialog_scene_build_v1(1280u,800u,&dialogs,commands,512u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK&&count>0u);
 assert(nusantara_arm64_file_manager_dialog_scene_build_v1(1280u,800u,&dialogs,commands,1u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL);
 assert(nusantara_arm64_file_manager_dialog_scene_build_v1(320u,200u,&dialogs,commands,512u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT);
 return 0;
}
