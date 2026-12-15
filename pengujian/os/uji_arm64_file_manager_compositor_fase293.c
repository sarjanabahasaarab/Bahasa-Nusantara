/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-compositor-v1.h"
#include <assert.h>
#include <string.h>
int main(void) {
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_scroll_state_t scroll={0};
 nusantara_arm64_desktop_draw_command_t commands[512];
 size_t count=1u;
 memset(&controller,0,sizeof(controller));
 memset(&interaction,0,sizeof(interaction));
 commands[0]=(nusantara_arm64_desktop_draw_command_t){
  NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,0,0,10u,10u,1u,2u,3u,255u};
 assert(nusantara_arm64_fm_scroll_sync_v1(&scroll,428u,342u,0u)==
        NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(nusantara_arm64_file_manager_compositor_append_v1(640u,480u,
  &controller,&interaction,&scroll,commands,512u,&count)==
  NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 assert(count==1u);
 assert(commands[0].width==10u);
 assert(nusantara_arm64_file_manager_compositor_append_v1(640u,480u,
  &controller,&interaction,&scroll,commands,1u,&count)==
  NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL);
 assert(nusantara_arm64_file_manager_compositor_append_v1(640u,480u,
  &controller,&interaction,&scroll,commands,512u,NULL)==
  NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT);
 return 0;
}
