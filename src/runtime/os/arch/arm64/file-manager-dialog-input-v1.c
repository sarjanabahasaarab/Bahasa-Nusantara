/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-dialog-input-v1.h"
#include <string.h>
static int inside(int32_t x,int32_t y,int32_t l,int32_t t,uint32_t w,uint32_t h) {
 return x>=l&&y>=t&&(uint32_t)(x-l)<w&&(uint32_t)(y-t)<h;
}
static char *active_text(nusantara_arm64_fm_dialogs_t *d) {
 return d->action==NUSANTARA_ARM64_FM_ACTION_RENAME?d->new_name:d->destination_directory;
}
static size_t text_capacity(const nusantara_arm64_fm_dialogs_t *d) {
 return d->action==NUSANTARA_ARM64_FM_ACTION_RENAME?
  sizeof(d->new_name):sizeof(d->destination_directory);
}
static nusantara_arm64_fm_dialog_status_t confirm(
 nusantara_arm64_fm_dialog_input_t *in,nusantara_arm64_fm_dialogs_t *d,
 nusantara_arm64_fm_dialog_input_result_t *r) {
 nusantara_arm64_fm_dialog_status_t st=nusantara_arm64_fm_dialog_confirm_v1(d);
 if(st==NUSANTARA_ARM64_FM_DIALOG_OK) {
  in->field_focused=0;*r=NUSANTARA_ARM64_FM_DIALOG_INPUT_CONFIRMED;
 }
 return st;
}
void nusantara_arm64_fm_dialog_input_init_v1(nusantara_arm64_fm_dialog_input_t *in) {
 if(in)in->field_focused=0;
}
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_input_dispatch_v1(
 nusantara_arm64_fm_dialog_input_t *in,nusantara_arm64_fm_dialogs_t *d,
 uint32_t sw,uint32_t sh,const nusantara_arm64_fm_dialog_input_event_t *ev,
 nusantara_arm64_fm_dialog_input_result_t *result) {
 int32_t left,top;char *text;size_t n,cap;
 if(!in||!d||!ev||!result||sw<640u||sh<480u)
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 *result=NUSANTARA_ARM64_FM_DIALOG_INPUT_IGNORED;
 if(!d->open)return NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN;
 left=(int32_t)(sw-520u)/2;top=(int32_t)(sh-280u)/2;
 if(ev->kind==NUSANTARA_ARM64_FM_DIALOG_POINTER) {
  if(inside(ev->x,ev->y,left+24,top+154,472u,42u)) {
   in->field_focused=1;return NUSANTARA_ARM64_FM_DIALOG_OK;
  }
  if(inside(ev->x,ev->y,left+244,top+222,116u,38u)) {
   if(nusantara_arm64_fm_dialog_cancel_v1(d)!=NUSANTARA_ARM64_FM_DIALOG_OK)
    return NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN;
   in->field_focused=0;*result=NUSANTARA_ARM64_FM_DIALOG_INPUT_CANCELLED;
   return NUSANTARA_ARM64_FM_DIALOG_OK;
  }
  if(inside(ev->x,ev->y,left+376,top+222,120u,38u))
   return confirm(in,d,result);
  if(!inside(ev->x,ev->y,left,top,520u,280u))in->field_focused=0;
  return NUSANTARA_ARM64_FM_DIALOG_OK;
 }
 if(!in->field_focused)return NUSANTARA_ARM64_FM_DIALOG_OK;
 text=active_text(d);cap=text_capacity(d);n=strlen(text);
 if(ev->kind==NUSANTARA_ARM64_FM_DIALOG_ESCAPE) {
  if(nusantara_arm64_fm_dialog_cancel_v1(d)!=NUSANTARA_ARM64_FM_DIALOG_OK)
   return NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN;
  in->field_focused=0;*result=NUSANTARA_ARM64_FM_DIALOG_INPUT_CANCELLED;
  return NUSANTARA_ARM64_FM_DIALOG_OK;
 }
 if(ev->kind==NUSANTARA_ARM64_FM_DIALOG_ENTER)return confirm(in,d,result);
 if(ev->kind==NUSANTARA_ARM64_FM_DIALOG_BACKSPACE) {
  if(n>0u){text[n-1u]='\0';*result=NUSANTARA_ARM64_FM_DIALOG_INPUT_EDITED;}
  return NUSANTARA_ARM64_FM_DIALOG_OK;
 }
 if(ev->kind==NUSANTARA_ARM64_FM_DIALOG_CHARACTER) {
  unsigned char ch=(unsigned char)ev->character;
  if(ch<32u||ch>126u)return NUSANTARA_ARM64_FM_DIALOG_INVALID_NAME;
  if(n+1u>=cap)return NUSANTARA_ARM64_FM_DIALOG_INVALID_NAME;
  if(d->action==NUSANTARA_ARM64_FM_ACTION_RENAME&&
     (ch=='/'||ch=='\\'||ch==':'))return NUSANTARA_ARM64_FM_DIALOG_INVALID_NAME;
  text[n]= (char)ch;text[n+1u]='\0';
  *result=NUSANTARA_ARM64_FM_DIALOG_INPUT_EDITED;
  return NUSANTARA_ARM64_FM_DIALOG_OK;
 }
 return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
}
