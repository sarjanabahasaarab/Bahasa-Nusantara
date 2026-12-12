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
    !brand_mark(c,cap,&n,7,4,20u)||\n    !label(c,cap,&n,"NUSANTARA OS",34,10,120u)||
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
   if(!rect(c,cap,&n,(int32_t)ix,(int32_t)(dock_y+12u),20u,20u,
      (uint8_t)(65u+i*18u), (uint8_t)(135u+i*8u),210u))
    return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
  }
 }
 if(start_open) {
  panel_w=sw<392u?(sw>16u?sw-16u:sw):360u;
  panel_h=sh>380u?320u:(sh>100u?sh-80u:sh);
  panel_y=sh>panel_h+64u?sh-panel_h-64u:28u;
  if(!rect(c,cap,&n,8,(int32_t)panel_y,panel_w,panel_h,31u,43u,63u)||
     !rect(c,cap,&n,20,(int32_t)(panel_y+14u),panel_w-24u,30u,48u,64u,87u)||
     !brand_mark(c,cap,&n,22,(int32_t)(panel_y+18u),34u)||\n     !label(c,cap,&n,"PENGGUNA",64,(int32_t)(panel_y+35u),90u)||\n     !label(c,cap,&n,"CARI APLIKASI",30,(int32_t)(panel_y+65u),150u)||
     !label(c,cap,&n,"APLIKASI",24,(int32_t)(panel_y+62u),80u)||
     !label(c,cap,&n,"BERKAS",28,(int32_t)(panel_y+91u),80u)||
     !label(c,cap,&n,"PERAMBAN",28,(int32_t)(panel_y+119u),90u)||
     !label(c,cap,&n,"PENGATURAN",28,(int32_t)(panel_y+147u),100u)||
     !label(c,cap,&n,"TERMINAL",28,(int32_t)(panel_y+175u),90u)||
     !label(c,cap,&n,"DOKUMEN",28,(int32_t)(panel_y+203u),90u))
   return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 }
 *out_count=n;return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
