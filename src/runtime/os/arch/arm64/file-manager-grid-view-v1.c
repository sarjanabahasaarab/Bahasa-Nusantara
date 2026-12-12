/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-grid-view-v1.h"
#include "desktop-text-renderer-v1.h"
#include <string.h>
static int rect(nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *n,
 int32_t x,int32_t y,uint32_t w,uint32_t h,uint8_t r,uint8_t g,uint8_t b) {
 if(!c||*n>=cap)return 0;
 c[*n]=(nusantara_arm64_desktop_draw_command_t){
  NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y,w,h,r,g,b,255u};
 ++*n;return 1;
}
static int text(nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *n,
 const char *s,int32_t x,int32_t y,uint8_t r,uint8_t g,uint8_t b) {
 size_t used=0u;
 if(!c||*n>cap)return 0;
 if(nusantara_arm64_desktop_text_build_v1(s,x,y,1u,r,g,b,255u,
    c+*n,cap-*n,&used)!=NUSANTARA_ARM64_TEXT_OK)return 0;
 *n+=used;return 1;
}
static void short_name(char out[25],const char *in) {
 size_t i=0u;
 while(i<24u&&in[i]!='\\0'){out[i]=in[i];++i;}
 if(in[i]!='\\0'&&i>=21u){out[21]='.';out[22]='.';out[23]='.';i=24u;}
 out[i]='\\0';
}
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_grid_scene_build_v1(
 uint32_t ww,uint32_t ch,const nusantara_arm64_fm_controller_t *controller,
 const nusantara_arm64_fm_interaction_t *interaction,size_t first,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count) {
 nusantara_arm64_fm_grid_layout_t layout;
 size_t i,n=0u;uint32_t grid_w,grid_h;
 if(!out_count||!controller||!interaction||ww<640u||ch<480u||
    (capacity&&!commands))return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 *out_count=0u;
 grid_w=ww>212u?ww-212u:0u;grid_h=ch>138u?ch-138u:0u;
 if(nusantara_arm64_fm_grid_layout_build_v1(grid_w,grid_h,
     controller->item_count,first,&layout)!=NUSANTARA_ARM64_FM_GRID_OK)
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 for(i=0u;i<layout.visible_count;i++) {
  nusantara_arm64_fm_grid_cell_t cell;size_t index;
  const nusantara_arm64_fm_view_item_t *item;char label[25];
  int selected;
  if(nusantara_arm64_fm_grid_cell_at_v1(&layout,i,&cell)!=NUSANTARA_ARM64_FM_GRID_OK)
   return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
  index=cell.item_index;item=&controller->items[index];
  selected=interaction->selected[index]!=0u;
  short_name(label,item->name);
  if(selected&&!rect(commands,capacity,&n,212+cell.x-3,138+cell.y-3,
       cell.width+6u,cell.height+6u,225u,184u,91u))
   return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
  if(!rect(commands,capacity,&n,212+cell.x,138+cell.y,cell.width,cell.height,
       selected?47u:35u,selected?74u:52u,selected?98u:70u)||
     !rect(commands,capacity,&n,212+cell.x+54,138+cell.y+12,36u,28u,
       item->kind==NUSANTARA_ARM64_FM_DIRECTORY?225u:110u,
       item->kind==NUSANTARA_ARM64_FM_DIRECTORY?184u:170u,
       item->kind==NUSANTARA_ARM64_FM_DIRECTORY?91u:205u)||
     !text(commands,capacity,&n,label,212+cell.x+8,138+cell.y+70,
       245u,248u,252u))
   return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 }
 *out_count=n;return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
