/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-scroll-renderer-v1.h"
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_scrollbar_scene_build_v1(
 const nusantara_arm64_fm_scroll_state_t *s,uint32_t ww,uint32_t ch,
 nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *out) {
 nusantara_arm64_fm_scrollbar_t bar;
 uint32_t track_h;
 if(!s||!out||(cap&&!c)||ww<640u||ch<480u)
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 *out=0u;track_h=ch>154u?ch-154u:0u;
 if(track_h==0u)return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 if(nusantara_arm64_fm_scrollbar_build_v1(s,(int32_t)ww-18,138,track_h,&bar)!=NUSANTARA_ARM64_FM_SCROLL_OK)
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 if(!bar.visible)return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
 if(cap<2u)return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 c[0]=(nusantara_arm64_desktop_draw_command_t){
  NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)ww-18,138,6u,track_h,42u,49u,59u,180u};
 c[1]=(nusantara_arm64_desktop_draw_command_t){
  NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)ww-19,
  138+(int32_t)bar.thumb_y,8u,bar.thumb_height,225u,184u,91u,255u};
 *out=2u;return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
