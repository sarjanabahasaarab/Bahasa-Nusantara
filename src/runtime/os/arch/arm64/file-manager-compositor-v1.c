/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-compositor-v1.h"
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_compositor_append_v1(
 uint32_t ww,uint32_t ch,const nusantara_arm64_fm_controller_t *controller,
 const nusantara_arm64_fm_interaction_t *interaction,
 const nusantara_arm64_fm_scroll_state_t *scroll,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,
 size_t *count) {
 size_t grid_count=0u,bar_count=0u,base;
 nusantara_arm64_desktop_shell_status_t st;
 if(!controller||!interaction||!scroll||!count||!commands||
    ww<640u||ch<480u||*count>capacity)
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 base=*count;
 if(base==capacity)
  return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 st=nusantara_arm64_file_manager_grid_scene_build_v1(ww,ch,controller,
   interaction,scroll->first_item,commands+base,capacity-base,&grid_count);
 if(st!=NUSANTARA_ARM64_DESKTOP_SHELL_OK)return st;
 if(grid_count>capacity-base)
  return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 st=nusantara_arm64_file_manager_scrollbar_scene_build_v1(scroll,ww,ch,
   commands+base+grid_count,capacity-base-grid_count,&bar_count);
 if(st!=NUSANTARA_ARM64_DESKTOP_SHELL_OK)return st;
 if(grid_count+bar_count>capacity-base)
  return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 *count=base+grid_count+bar_count;
 return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
