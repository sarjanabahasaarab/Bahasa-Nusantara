/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include "desktop-shell-scene-v1.h"
int main(void) {
 nusantara_arm64_desktop_draw_command_t commands[NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS];
 size_t count=0u,i;uint32_t top=0u,dock=0u;
 assert(nusantara_arm64_desktop_shell_scene_build_v1(1280u,800u,0u,
  commands,NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 assert(count>5u&&count<NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS);
 for(i=0u;i<count;i++) {
  if(commands[i].y==0&&commands[i].height==28u)top=1u;
  if(commands[i].y==742&&commands[i].height==48u)dock=1u;
 }
 assert(top&&dock);
 {
  size_t closed=count,opened=0u;
  assert(nusantara_arm64_desktop_shell_scene_build_v1(1280u,800u,1u,
   commands,NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&opened)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
  assert(opened>closed+20u);
 }
 assert(nusantara_arm64_desktop_shell_scene_build_v1(0u,800u,0u,commands,
  NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_shell_scene_build_v1(1280u,800u,2u,commands,
  NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_shell_scene_build_v1(1280u,800u,0u,commands,8u,
  &count)==NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL);
 {
  size_t files_count=0u;uint32_t window=0u,side=0u;
  assert(nusantara_arm64_file_manager_scene_build_v1(1280u,800u,"RUMAH / DOKUMEN",
   commands,NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&files_count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
  assert(files_count>30u&&files_count<NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS);
  for(i=0u;i<files_count;i++) {
   if(commands[i].y==36&&commands[i].width==1248u)window=1u;
   if(commands[i].x==16&&commands[i].y==121)side=1u;
  }
  assert(window&&side);
  assert(nusantara_arm64_file_manager_scene_build_v1(320u,240u,"RUMAH",
   commands,NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&files_count)==NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT);
  assert(nusantara_arm64_file_manager_scene_build_v1(1280u,800u,0,
   commands,NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&files_count)==NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT);
 }
 return 0;
}
