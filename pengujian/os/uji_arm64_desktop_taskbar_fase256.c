/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-taskbar-v1.h"
int main(void) {
 nusantara_arm64_window_manager_v1_t m;
 nusantara_arm64_window_config_v1_t cfg={40,40,300u,200u,80u,60u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_draw_command_t commands[NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS];
 size_t count=0u;uint32_t a=0u,b=0u,activated=0u;
 assert(nusantara_arm64_window_manager_init_v1(&m,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&m,&cfg,&a)==NUSANTARA_ARM64_WINDOW_OK);
 cfg.x=90;assert(nusantara_arm64_window_create_v1(&m,&cfg,&b)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_minimize_v1(&m,a)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_taskbar_build_v1(&m,0u,commands,
  NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(count==3u&&commands[0].y==560&&commands[0].height==40u);
 assert(commands[1].red==92u&&commands[2].red==62u);
 assert(nusantara_arm64_desktop_taskbar_activate_at_v1(&m,0u,20,580,&activated)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(activated==a&&m.active_id==a);
 assert(nusantara_arm64_window_get_v1(&m,a)->state==NUSANTARA_ARM64_WINDOW_NORMAL);
 assert(nusantara_arm64_desktop_taskbar_activate_at_v1(&m,0u,790,580,&activated)==NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND);
 assert(nusantara_arm64_desktop_taskbar_build_v1(&m,0u,commands,1u,&count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_BUFFER_TOO_SMALL);
 assert(nusantara_arm64_desktop_taskbar_build_v1(0,0u,commands,3u,&count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT);
 return 0;
}
