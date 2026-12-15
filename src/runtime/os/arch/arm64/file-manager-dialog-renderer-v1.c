/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-dialog-renderer-v1.h"
#include "desktop-text-renderer-v1.h"
#include <string.h>
static int put_rect(nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *n,
 int32_t x,int32_t y,uint32_t w,uint32_t h,uint8_t r,uint8_t g,uint8_t b) {
 if(!c||*n>=cap)return 0;
 c[*n]=(nusantara_arm64_desktop_draw_command_t){
  NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y,w,h,r,g,b,255u};
 ++*n;return 1;
}
static int put_text(nusantara_arm64_desktop_draw_command_t *c,size_t cap,size_t *n,
 const char *s,int32_t x,int32_t y,uint8_t r,uint8_t g,uint8_t b) {
 size_t used=0u;
 if(!c||*n>cap)return 0;
 if(nusantara_arm64_desktop_text_build_v1(s,x,y,1u,r,g,b,255u,
    c+*n,cap-*n,&used)!=NUSANTARA_ARM64_TEXT_OK)return 0;
 *n+=used;return 1;
}
static void copy_short(char out[65],const char *in) {
 size_t i=0u;
 if(in)while(i<64u&&in[i]!='\0'){out[i]=in[i];++i;}
 out[i]='\0';
}
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_dialog_scene_build_v1(uint32_t sw,uint32_t sh,
 const nusantara_arm64_fm_dialogs_t *d,nusantara_arm64_desktop_draw_command_t *c,
 size_t cap,size_t *out_count) {
 size_t n=0u;int32_t x,y;char source[65],field[65];
 const char *title,*field_label,*button;
 if(!out_count||!d||sw<640u||sh<480u||(cap&& !c))
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 *out_count=0u;
 if(!d->open)return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
 if(!d->controller||d->source_index>=d->controller->item_count)
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 if(d->action==NUSANTARA_ARM64_FM_ACTION_COPY) {
  title="SALIN BERKAS";field_label="FOLDER TUJUAN";button="SALIN";
  copy_short(field,d->destination_directory);
 } else if(d->action==NUSANTARA_ARM64_FM_ACTION_MOVE) {
  title="PINDAH BERKAS";field_label="FOLDER TUJUAN";button="PINDAH";
  copy_short(field,d->destination_directory);
 } else if(d->action==NUSANTARA_ARM64_FM_ACTION_RENAME) {
  title="GANTI NAMA BERKAS";field_label="NAMA BARU";button="SIMPAN";
  copy_short(field,d->new_name);
 } else return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 copy_short(source,d->controller->items[d->source_index].name);
 x=(int32_t)(sw-520u)/2;y=(int32_t)(sh-280u)/2;
 if(!put_rect(c,cap,&n,x,y,520u,280u,17u,29u,47u)||
    !put_rect(c,cap,&n,x,y,520u,3u,225u,184u,91u)||
    !put_text(c,cap,&n,title,x+24,y+34,245u,248u,252u)||
    !put_text(c,cap,&n,"BERKAS SUMBER",x+24,y+76,151u,169u,187u)||
    !put_text(c,cap,&n,source,x+24,y+98,245u,248u,252u)||
    !put_text(c,cap,&n,field_label,x+24,y+142,151u,169u,187u)||
    !put_rect(c,cap,&n,x+24,y+154,472u,42u,35u,52u,70u)||
    !put_text(c,cap,&n,field[0]?field:"Pilih atau masukkan nilai",x+36,y+180,
      field[0]?245u:137u,field[0]?248u:151u,field[0]?252u:165u)||
    !put_rect(c,cap,&n,x+244,y+222,116u,38u,65u,91u,112u)||
    !put_rect(c,cap,&n,x+376,y+222,120u,38u,37u,105u,91u)||
    !put_text(c,cap,&n,"BATAL",x+280,y+246,245u,248u,252u)||
    !put_text(c,cap,&n,button,x+412,y+246,245u,248u,252u))
  return NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL;
 *out_count=n;return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
