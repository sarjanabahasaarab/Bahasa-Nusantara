/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-interaction-renderer-v1.h"
#include "desktop-text-renderer-v1.h"
static int put_rect(nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *n,
 int32_t x,int32_t y,uint32_t w,uint32_t h,uint8_t r,uint8_t g,uint8_t b) {
 if(*n>=cap)return 0;
 c[*n]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y,w,h,r,g,b,255u};++*n;return 1;
}
static int put_text(nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *n,const char *s,int32_t x,int32_t y) {
 size_t used=0u;
 if(nusantara_arm64_desktop_text_build_v1(s,x,y,1u,245u,248u,252u,255u,c+*n,cap-*n,&used)!=NUSANTARA_ARM64_TEXT_OK)return 0;
 *n+=used;return 1;
}
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_interaction_scene_build_v1(uint32_t sw,uint32_t sh,const nusantara_arm64_fm_interaction_t *ui,nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *out_count) {
 size_t n=0u,i;uint32_t ww,wh,sidebar,content_w,tile_w;
 if(!out_count||!ui||!ui->controller||sw<640u||sh<480u||(cap&&!c))return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 *out_count=0u;ww=sw-32u;wh=sh-88u;sidebar=196u;content_w=ww-sidebar-1u;tile_w=(content_w-64u)/3u;
 for(i=0u;i<ui->controller->item_count&&i<NUSANTARA_ARM64_FM_SELECTION_MAX&&i<6u;i++) {
  uint32_t col=(uint32_t)i%3u,row=(uint32_t)i/3u;
  int32_t x=(int32_t)(16u+sidebar+18u+col*(tile_w+8u)),y=(int32_t)(36u+138u+row*116u);
  if(ui->selected[i]&&(!put_rect(c,cap,&n,x-2,y-2,tile_w+4u,108u,225u,184u,91u)||!put_rect(c,cap,&n,x,y,tile_w,104u,47u,74u,98u)))return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 }
 if(ui->context_menu_open) {
  int32_t x=(int32_t)(sw>420u?sw-250u:sw-260u),y=170;
  if(!put_rect(c,cap,&n,x,y,220u,ui->selection_count>1u?58u:118u,26u,39u,58u))return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
  if(ui->selection_count==1u) {
   if(!put_text(c,cap,&n,"SALIN",x+12,y+18)||!put_text(c,cap,&n,"PINDAH",x+12,y+42)||!put_text(c,cap,&n,"GANTI NAMA",x+12,y+66)||!put_text(c,cap,&n,"HAPUS",x+12,y+90))return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
  } else if(!put_text(c,cap,&n,"HAPUS PILIHAN",x+12,y+24)||!put_text(c,cap,&n,"BATAL",x+12,y+46))return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 }
 if(ui->delete_confirmation_open) {
  int32_t x=(int32_t)(sw-360u)/2,y=(int32_t)(sh-156u)/2;
  if(!put_rect(c,cap,&n,x,y,360u,156u,17u,29u,47u)||!put_rect(c,cap,&n,x,y,360u,2u,225u,184u,91u)||!put_text(c,cap,&n,"KONFIRMASI PENGHAPUSAN",x+18,y+30)||!put_text(c,cap,&n,"HAPUS BERKAS YANG DIPILIH?",x+18,y+62)||!put_rect(c,cap,&n,x+18,y+92,142u,38u,65u,91u,112u)||!put_rect(c,cap,&n,x+190,y+92,150u,38u,155u,47u,55u)||!put_text(c,cap,&n,"BATAL",x+58,y+116)||!put_text(c,cap,&n,"HAPUS",x+236,y+116))return NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR;
 }
 *out_count=n;return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
