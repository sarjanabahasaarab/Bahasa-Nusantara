/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-shell-scene-v1.h"
#include "desktop-text-renderer-v1.h"
static int rect(nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *n,
 int32_t x,int32_t y,uint32_t w,uint32_t h,uint8_t r,uint8_t g,uint8_t b) {
 if(!w||!h)return 1;
 if(*n>=cap)return 0;
 c[*n]=(nusantara_arm64_desktop_draw_command_t){
  NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y,w,h,r,g,b,255u};
 ++*n;return 1;
}
/* Native geometric interpretation of the official gate-and-ribbon mark.
 * The renderer has rectangle primitives only; this keeps branding native. */
static int brand_mark(nusantara_arm64_desktop_draw_command_t *c,size_t cap,
 size_t *n,int32_t x,int32_t y,uint32_t size) {
 uint32_t u=size/16u;if(u==0u)u=1u;
 if(!rect(c,cap,n,x,y,size,size,16u,24u,45u)||
    !rect(c,cap,n,x+2*(int32_t)u,y+2*(int32_t)u,size-4u*u,2u*u,197u,43u,58u)||
    !rect(c,cap,n,x+4*(int32_t)u,y+4*(int32_t)u,2u*u,7u*u,225u,184u,91u)||
    !rect(c,cap,n,x+10*(int32_t)u,y+4*(int32_t)u,2u*u,7u*u,225u,184u,91u)||
    !rect(c,cap,n,x+6*(int32_t)u,y+5*(int32_t)u,4u*u,2u*u,255u,226u,155u)||
    !rect(c,cap,n,x+5*(int32_t)u,y+8*(int32_t)u,6u*u,2u*u,225u,184u,91u)||
    !rect(c,cap,n,x+3*(int32_t)u,y+11*(int32_t)u,10u*u,2u*u,197u,43u,58u)||
    !rect(c,cap,n,x+4*(int32_t)u,y+13*(int32_t)u,8u*u,u,248u,250u,252u))return 0;
 return 1;
}
/* Distinct app glyphs built from bounded native rectangle primitives. */
static int app_icon(nusantara_arm64_desktop_draw_command_t *c,size_t cap,
 size_t *n,int32_t x,int32_t y,uint32_t size,uint32_t kind) {
 uint32_t u=size/8u;if(u<2u)u=2u;
 uint8_t r=45u,g=151u,b=224u;
 if(kind==2u){r=30u;g=170u;b=135u;}
 else if(kind==3u){r=24u;g=27u;b=34u;}
 else if(kind==4u){r=120u;g=132u;b=150u;}
 else if(kind==5u){r=145u;g=83u;b=222u;}
 else if(kind==6u){r=48u;g=113u;b=225u;}
 if(!rect(c,cap,n,x,y,size,size,r,g,b))return 0;
 if(kind==1u)return rect(c,cap,n,x+u,y+2u*u,size/2u,2u*u,135u,211u,250u)&&
  rect(c,cap,n,x+u,y+4u*u,size-2u*u,size/2u,180u,225u,255u);
 if(kind==2u)return rect(c,cap,n,x+u,y+u,size-2u*u,u,225u,250u,255u)&&
  rect(c,cap,n,x+u,y+size/2u,size-2u*u,u,225u,250u,255u)&&
  rect(c,cap,n,x+size/2u,y+u,u,size-2u*u,225u,250u,255u);
 if(kind==3u)return rect(c,cap,n,x+u,y+2u*u,size-2u*u,u,110u,230u,155u)&&
  rect(c,cap,n,x+2u,y+4u*u,2u,u,110u,230u,155u)&&
  rect(c,cap,n,x+4u,y+5u*u,size/2u,u,110u,230u,155u);
 if(kind==4u)return rect(c,cap,n,x+3u*u,y+3u*u,2u*u,2u*u,225u,232u,240u)&&
  rect(c,cap,n,x+3u*u,y+u,2u*u,u,225u,232u,240u)&&
  rect(c,cap,n,x+3u*u,y+6u*u,2u*u,u,225u,232u,240u)&&
  rect(c,cap,n,x+u,y+3u*u,u,2u*u,225u,232u,240u)&&
  rect(c,cap,n,x+6u*u,y+3u*u,u,2u*u,225u,232u,240u);
 return rect(c,cap,n,x+u,y+u,size-2u*u,size-2u*u,235u,238u,255u)&&
  rect(c,cap,n,x+2u,y+size/2u,size-4u,2u*u,90u,190u,245u);
}
static int label(nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *n,
 const char *s,int32_t x,int32_t y,uint32_t max_width) {
 size_t count=0u;
 if(max_width<6u)return 1;
 if(nusantara_arm64_desktop_text_build_v1(s,x,y,1u,240u,245u,252u,255u,
   c+*n,cap-*n,&count)!=NUSANTARA_ARM64_TEXT_OK)return 0;
 *n+=count;return 1;
}
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_desktop_shell_scene_build_v1(uint32_t sw,uint32_t sh,
 uint32_t start_open,nusantara_arm64_desktop_draw_command_t *c,size_t cap,
 size_t *out_count) {
 size_t n=0u;uint32_t dock_w,dock_x,dock_y,panel_w,panel_h,panel_y;
 if(!out_count||sw<320u||sh<200u||start_open>1u||(cap&&!c))
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 *out_count=0u;
 if(cap<NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS)
  return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 /* Opaque navy top bar: intentionally works before alpha/blur support exists. */
 if(!rect(c,cap,&n,0,0,sw,28u,18u,31u,52u)||
    !brand_mark(c,cap,&n,7,4,20u)||
    !label(c,cap,&n,"NUSANTARA OS",34,10,120u)||
    !label(c,cap,&n,"BERKAS",112,10,48u)||
    !label(c,cap,&n,"EDIT",168,10,30u)||
    !label(c,cap,&n,"LIHAT",208,10,36u)||
    !label(c,cap,&n,"BANTU",254,10,36u))
  return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 /* Dock: centered rounded-look panel built from simple opaque rectangles. */
 dock_w=sw<360u?(sw>24u?sw-24u:sw):336u;
 dock_x=(sw-dock_w)/2u;dock_y=sh>60u?sh-58u:sh-1u;
 if(!rect(c,cap,&n,(int32_t)dock_x,(int32_t)dock_y,dock_w,48u,35u,49u,70u))
  return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 {
  uint32_t count=sw<360u?4u:6u,slot=dock_w/(count+1u),i;
  if(slot<12u)slot=12u;
  for(i=0u;i<count;i++) {
   uint32_t ix=dock_x+slot/2u+i*slot;
   if(ix+20u>sw)break;
   if(i==0u) {
    if(!brand_mark(c,cap,&n,(int32_t)ix,(int32_t)(dock_y+12u),20u))
     return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
   } else if(!app_icon(c,cap,&n,(int32_t)ix,(int32_t)(dock_y+12u),20u,i))
    return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
  }
 }
 if(start_open) {
  panel_w=sw<392u?(sw>16u?sw-16u:sw):360u;
  panel_h=sh>380u?320u:(sh>100u?sh-80u:sh);
  panel_y=sh>panel_h+64u?sh-panel_h-64u:28u;
  if(!rect(c,cap,&n,8,(int32_t)panel_y,panel_w,panel_h,31u,43u,63u)||
     !rect(c,cap,&n,20,(int32_t)(panel_y+14u),panel_w-24u,30u,48u,64u,87u)||
     !brand_mark(c,cap,&n,22,(int32_t)(panel_y+18u),34u)||
     !label(c,cap,&n,"PENGGUNA",64,(int32_t)(panel_y+35u),90u)||
     !label(c,cap,&n,"CARI APLIKASI",30,(int32_t)(panel_y+65u),150u)||
     !label(c,cap,&n,"APLIKASI FAVORIT",24,(int32_t)(panel_y+105u),130u)||
     !app_icon(c,cap,&n,24,(int32_t)(panel_y+119u),18u,1u)||
     !label(c,cap,&n,"BERKAS",52,(int32_t)(panel_y+132u),80u)||
     !app_icon(c,cap,&n,24,(int32_t)(panel_y+147u),18u,2u)||
     !label(c,cap,&n,"PERAMBAN",52,(int32_t)(panel_y+160u),90u)||
     !app_icon(c,cap,&n,24,(int32_t)(panel_y+175u),18u,3u)||
     !label(c,cap,&n,"TERMINAL",52,(int32_t)(panel_y+188u),90u)||
     !app_icon(c,cap,&n,24,(int32_t)(panel_y+203u),18u,4u)||
     !label(c,cap,&n,"PENGATURAN",52,(int32_t)(panel_y+216u),100u)||
     !app_icon(c,cap,&n,24,(int32_t)(panel_y+231u),18u,5u)||
     !label(c,cap,&n,"GALERI",52,(int32_t)(panel_y+244u),90u))
   return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 }
 *out_count=n;return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}


/* Phase 273: native File Manager window scene. The current framebuffer
 * renderer supports opaque rectangles and bitmap text only. */
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_scene_build_v1(uint32_t sw,uint32_t sh,
 const char *current_path,nusantara_arm64_desktop_draw_command_t *c,
 size_t cap,size_t *out_count) {
 size_t n=0u;uint32_t wx,wy,ww,wh,sidebar=196u,content_x,content_w;
 if(!out_count||sw<640u||sh<480u||!current_path||(cap&&!c))
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 *out_count=0u;
 if(cap<NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS)
  return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 wx=16u;wy=36u;ww=sw-32u;wh=sh-88u;
 if(ww<sidebar+300u||wh<300u)
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 content_x=wx+sidebar+1u;content_w=ww-sidebar-1u;
 /* Window frame and title bar. */
 if(!rect(c,cap,&n,(int32_t)wx,(int32_t)wy,ww,wh,20u,31u,49u)||
    !rect(c,cap,&n,(int32_t)(wx+1u),(int32_t)(wy+1u),ww-2u,38u,39u,55u,76u)||
    !label(c,cap,&n,"BERKAS", (int32_t)(wx+18u),(int32_t)(wy+15u),80u)||
    !rect(c,cap,&n,(int32_t)(wx+ww-76u),(int32_t)(wy+10u),12u,12u,220u,225u,235u)||
    !rect(c,cap,&n,(int32_t)(wx+ww-48u),(int32_t)(wy+10u),12u,12u,220u,225u,235u)||
    !rect(c,cap,&n,(int32_t)(wx+ww-24u),(int32_t)(wy+10u),12u,12u,220u,95u,100u))
  return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 /* Navigation row: back/forward/up, editable-looking path and search field. */
 if(!rect(c,cap,&n,(int32_t)wx,(int32_t)(wy+39u),ww,46u,29u,43u,61u)||
    !label(c,cap,&n,"<", (int32_t)(wx+18u),(int32_t)(wy+58u),12u)||
    !label(c,cap,&n,">", (int32_t)(wx+48u),(int32_t)(wy+58u),12u)||
    !label(c,cap,&n,"^", (int32_t)(wx+78u),(int32_t)(wy+58u),12u)||
    !rect(c,cap,&n,(int32_t)(wx+112u),(int32_t)(wy+48u),ww-330u,28u,46u,62u,82u)||
    !label(c,cap,&n,current_path,(int32_t)(wx+124u),(int32_t)(wy+59u),ww-354u)||
    !rect(c,cap,&n,(int32_t)(wx+ww-202u),(int32_t)(wy+48u),180u,28u,46u,62u,82u)||
    !label(c,cap,&n,"CARI", (int32_t)(wx+ww-188u),(int32_t)(wy+59u),50u))
  return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 /* Sidebar and storage summary. */
 if(!rect(c,cap,&n,(int32_t)wx,(int32_t)(wy+85u),sidebar,wh-86u,25u,38u,55u)||
    !rect(c,cap,&n,(int32_t)content_x,(int32_t)(wy+85u),1u,wh-86u,58u,72u,91u)||
    !label(c,cap,&n,"TEMPAT", (int32_t)(wx+18u),(int32_t)(wy+108u),90u)||
    !label(c,cap,&n,"BERANDA", (int32_t)(wx+28u),(int32_t)(wy+140u),100u)||
    !label(c,cap,&n,"DOKUMEN", (int32_t)(wx+28u),(int32_t)(wy+170u),100u)||
    !label(c,cap,&n,"UNDUHAN", (int32_t)(wx+28u),(int32_t)(wy+200u),100u)||
    !label(c,cap,&n,"GAMBAR", (int32_t)(wx+28u),(int32_t)(wy+230u),100u)||
    !label(c,cap,&n,"PENYIMPANAN", (int32_t)(wx+18u),(int32_t)(wy+286u),130u)||
    !label(c,cap,&n,"PERANGKAT", (int32_t)(wx+28u),(int32_t)(wy+318u),100u)||
    !rect(c,cap,&n,(int32_t)(wx+20u),(int32_t)(wy+344u),sidebar-40u,8u,55u,70u,88u)||
    !rect(c,cap,&n,(int32_t)(wx+20u),(int32_t)(wy+344u),(sidebar-40u)/2u,8u,55u,155u,220u))
  return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 /* Main area: folder tiles; each tile has its own simple native glyph. */
 if(!label(c,cap,&n,"FOLDER DAN BERKAS", (int32_t)(content_x+24u),(int32_t)(wy+112u),180u))
  return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 {
  static const char *names[6]={"DOKUMEN","GAMBAR","MUSIK","VIDEO","UNDUHAN","PROYEK"};
  uint32_t i,tile_w=(content_w-64u)/3u,tile_h=104u;
  for(i=0u;i<6u;i++) {
   uint32_t col=i%3u,row=i/3u,tx=content_x+18u+col*(tile_w+8u);
   uint32_t ty=wy+138u+row*(tile_h+12u);
   if(!rect(c,cap,&n,(int32_t)tx,(int32_t)ty,tile_w,tile_h,34u,49u,68u)||
      !app_icon(c,cap,&n,(int32_t)(tx+14u),(int32_t)(ty+20u),30u,(i%5u)+1u)||
      !label(c,cap,&n,names[i],(int32_t)(tx+56u),(int32_t)(ty+38u),tile_w-64u))
    return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
  }
 }
 /* Footer reports item count and available space without claiming real I/O. */
 if(!label(c,cap,&n,"6 LOKASI CONTOH  |  DATA DEMO", (int32_t)(content_x+20u),
   (int32_t)(wy+wh-22u),240u))
  return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 *out_count=n;return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
