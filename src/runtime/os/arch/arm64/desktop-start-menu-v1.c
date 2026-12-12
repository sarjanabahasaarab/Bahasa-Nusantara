/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-start-menu-v1.h"
#include "desktop-text-renderer-v1.h"
#include <string.h>
#include <stddef.h>
static const char *const label[NUSANTARA_ARM64_DESKTOP_START_MENU_ITEM_COUNT]={"BERKAS","PERAMBAN","EDITOR","TERMINAL","PENGATURAN"};
static const uint8_t warna[ NUSANTARA_ARM64_DESKTOP_START_MENU_ITEM_COUNT ][3]={
 {55u,104u,164u},{48u,125u,145u},{113u,88u,166u},{72u,82u,101u},{48u,132u,112u}
};
static void batas_panel(uint32_t sw,uint32_t sh,uint32_t *left,uint32_t *top,
 uint32_t *width,uint32_t *height) {
 *width=sw<NUSANTARA_ARM64_DESKTOP_START_MENU_WIDTH?sw:NUSANTARA_ARM64_DESKTOP_START_MENU_WIDTH;
 *height=sh>NUSANTARA_ARM64_DESKTOP_START_MENU_HEIGHT+40u?
  NUSANTARA_ARM64_DESKTOP_START_MENU_HEIGHT: (sh>40u?sh-40u:sh);
 *left=sw>*width?8u:0u;
 if(*left+*width>sw)*left=sw-*width;
 *top=sh>40u+*height?sh-40u-*height:0u;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_build_v1(uint32_t sw,uint32_t sh,int open,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count) {
 uint32_t left,top,width,height;size_t i,count=0u;uint32_t cellw,cellh;
 if(!out_count||sw==0u||sh==0u||(capacity&& !commands))
  return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 *out_count=0u;if(!open)return NUSANTARA_ARM64_START_MENU_OK;
 if(capacity<NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_COMMANDS)
  return NUSANTARA_ARM64_START_MENU_BUFFER_TOO_SMALL;
 batas_panel(sw,sh,&left,&top,&width,&height);
 commands[count++]=(nusantara_arm64_desktop_draw_command_t){
  NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)left,(int32_t)top,
  width,height,25u,31u,43u,245u};
 cellw=width>24u?(width-24u)/2u:1u;
 cellh=height>48u?(height-48u)/3u:1u;
 for(i=0u;i<NUSANTARA_ARM64_DESKTOP_START_MENU_ITEM_COUNT;i++) {
  uint32_t col=(uint32_t)(i%2u),row=(uint32_t)(i/2u);
  uint32_t x=left+8u+col*(cellw+8u),y=top+8u+row*(cellh+8u);
  uint32_t maxw=left+width>x?left+width-x:0u;
  uint32_t maxh=top+height>y?top+height-y:0u;
  uint32_t w=cellw<maxw?cellw:maxw,h=cellh<maxh?cellh:maxh;
  if(!w||!h)continue;
  commands[count++]=(nusantara_arm64_desktop_draw_command_t){
   NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)x,(int32_t)y,w,h,
   warna[i][0],warna[i][1],warna[i][2],255u};
  commands[count++]=(nusantara_arm64_desktop_draw_command_t){
   NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)(x+8u),(int32_t)(y+8u),
   12u,12u,235u,240u,248u,255u};
  {
   nusantara_arm64_desktop_draw_command_t glyphs[NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_LABEL_COMMANDS];
   size_t glyph_count=0u;
   uint32_t text_y=y+(h>17u?h-14u:2u);
   if(nusantara_arm64_desktop_text_build_v1(label[i],(int32_t)(x+4u),(int32_t)text_y,
      1u,245u,248u,252u,255u,glyphs,
      NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_LABEL_COMMANDS,&glyph_count)!=NUSANTARA_ARM64_TEXT_OK)
    return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
   if(glyph_count>NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_COMMANDS-count)
    return NUSANTARA_ARM64_START_MENU_BUFFER_TOO_SMALL;
   memcpy(&commands[count],glyphs,glyph_count*sizeof(glyphs[0]));
   count+=glyph_count;
  }
 }
 *out_count=count;return NUSANTARA_ARM64_START_MENU_OK;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_hit_test_v1(uint32_t sw,uint32_t sh,int open,
 int32_t x,int32_t y,nusantara_arm64_start_menu_app_t *out_app) {
 uint32_t left,top,width,height,cellw,cellh;uint32_t col,row;
 if(!out_app||sw==0u||sh==0u)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 *out_app=(nusantara_arm64_start_menu_app_t)0;
 if(!open||x<0||y<0)return NUSANTARA_ARM64_START_MENU_NOT_FOUND;
 batas_panel(sw,sh,&left,&top,&width,&height);
 cellw=width>24u?(width-24u)/2u:1u;cellh=height>48u?(height-48u)/3u:1u;
 if((uint32_t)x<left+8u||(uint32_t)y<top+8u||
  (uint32_t)x>=left+width||(uint32_t)y>=top+height)
  return NUSANTARA_ARM64_START_MENU_NOT_FOUND;
 col=((uint32_t)x-(left+8u))/(cellw+8u);
 row=((uint32_t)y-(top+8u))/(cellh+8u);
 if(col>1u||row>2u)return NUSANTARA_ARM64_START_MENU_NOT_FOUND;
 if(((uint32_t)x-(left+8u))%(cellw+8u)>=cellw||
  ((uint32_t)y-(top+8u))%(cellh+8u)>=cellh)
  return NUSANTARA_ARM64_START_MENU_NOT_FOUND;
 if(row*2u+col>=NUSANTARA_ARM64_DESKTOP_START_MENU_ITEM_COUNT)
  return NUSANTARA_ARM64_START_MENU_NOT_FOUND;
 *out_app=(nusantara_arm64_start_menu_app_t)(row*2u+col+1u);
 return NUSANTARA_ARM64_START_MENU_OK;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_launch_v1(nusantara_arm64_window_manager_v1_t *m,
 nusantara_arm64_start_menu_app_t app,uint32_t workspace,uint32_t *out_id) {
 size_t i;const char *unused=0;nusantara_arm64_window_config_v1_t cfg;
 (void)unused;
 if(!m||!out_id||!m->screen_width||!m->screen_height)
  return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 *out_id=0u;
 for(i=0u;i<NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY;i++) {
  nusantara_arm64_window_v1_t *w=&m->windows[i];
  if(w->id&&w->workspace==workspace&&
   ((app==NUSANTARA_ARM64_START_MENU_APP_FILES&&w->width==720u)||
    (app==NUSANTARA_ARM64_START_MENU_APP_BROWSER&&w->width==760u)||
    (app==NUSANTARA_ARM64_START_MENU_APP_EDITOR&&w->width==680u)||
    (app==NUSANTARA_ARM64_START_MENU_APP_TERMINAL&&w->width==640u)||
    (app==NUSANTARA_ARM64_START_MENU_APP_SETTINGS&&w->width==700u))) {
   nusantara_arm64_window_status_t st=w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED?
    nusantara_arm64_window_restore_v1(m,w->id):nusantara_arm64_window_focus_v1(m,w->id);
   if(st!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_START_MENU_WINDOW_ERROR;
   *out_id=w->id;return NUSANTARA_ARM64_START_MENU_OK;
  }
 }
 cfg.x=32+(int32_t)app*24;cfg.y=36+(int32_t)app*20;
 cfg.width=app==NUSANTARA_ARM64_START_MENU_APP_FILES?720u:
  app==NUSANTARA_ARM64_START_MENU_APP_BROWSER?760u:
  app==NUSANTARA_ARM64_START_MENU_APP_EDITOR?680u:
  app==NUSANTARA_ARM64_START_MENU_APP_TERMINAL?640u:700u;
 cfg.height=app==NUSANTARA_ARM64_START_MENU_APP_TERMINAL?420u:480u;
 cfg.min_width=320u;cfg.min_height=220u;cfg.max_width=0u;cfg.max_height=0u;
 cfg.workspace=workspace;cfg.flags=NUSANTARA_ARM64_WINDOW_RESIZABLE;
 if(nusantara_arm64_window_create_v1(m,&cfg,out_id)!=NUSANTARA_ARM64_WINDOW_OK)
  return NUSANTARA_ARM64_START_MENU_WINDOW_ERROR;
 return NUSANTARA_ARM64_START_MENU_OK;
}
