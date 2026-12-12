/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-input-v1.h"
static int inside(int32_t x,int32_t y,int32_t left,int32_t top,uint32_t w,uint32_t h) {
 return x>=left&&y>=top&&(uint32_t)(x-left)<w&&(uint32_t)(y-top)<h;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_pointer_release_v1(
 nusantara_arm64_fm_interaction_t *ui,uint32_t sw,uint32_t sh,
 int32_t x,int32_t y,int additive,nusantara_arm64_fm_input_event_t *ev) {
 uint32_t ww,sidebar=196u,content_w,tile_w;size_t i;
 if(!ui||!ui->controller||!ev||sw<640u||sh<480u||x<0||y<0||
    (uint32_t)x>=sw||(uint32_t)y>=sh)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 ev->result=NUSANTARA_ARM64_FM_INPUT_NOOP;ev->action=0;ev->item_index=0u;
 if(ui->delete_confirmation_open) {
  int32_t dx=(int32_t)(sw-360u)/2,dy=(int32_t)(sh-156u)/2;
  if(inside(x,y,dx+18,dy+92,142u,38u)) {
   if(nusantara_arm64_fm_interaction_cancel_delete_v1(ui)!=NUSANTARA_ARM64_FM_OK)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
   ev->result=NUSANTARA_ARM64_FM_INPUT_DELETE_CANCELLED;return NUSANTARA_ARM64_FM_OK;
  }
  if(inside(x,y,dx+190,dy+92,150u,38u)) {
   nusantara_arm64_fm_status_t st=nusantara_arm64_fm_interaction_confirm_delete_v1(ui);
   if(st==NUSANTARA_ARM64_FM_OK)ev->result=NUSANTARA_ARM64_FM_INPUT_DELETE_COMPLETED;
   return st;
  }
  return NUSANTARA_ARM64_FM_OK;
 }
 if(ui->context_menu_open) {
  int32_t mx=(int32_t)(sw>420u?sw-250u:sw-260u),my=170;
  if(ui->selection_count==1u) {
   static const nusantara_arm64_fm_action_t actions[4]={
    NUSANTARA_ARM64_FM_ACTION_COPY,NUSANTARA_ARM64_FM_ACTION_MOVE,
    NUSANTARA_ARM64_FM_ACTION_RENAME,NUSANTARA_ARM64_FM_ACTION_DELETE};
   for(i=0u;i<4u;i++)if(inside(x,y,mx+4,my+4+(int32_t)i*24,212u,22u)) {
    if(actions[i]==NUSANTARA_ARM64_FM_ACTION_DELETE) {
     nusantara_arm64_fm_status_t st=nusantara_arm64_fm_interaction_request_delete_v1(ui);
     if(st==NUSANTARA_ARM64_FM_OK)ev->result=NUSANTARA_ARM64_FM_INPUT_ACTION_READY;
     ev->action=actions[i];ev->item_index=ui->context_index;return st;
    }
    ev->result=NUSANTARA_ARM64_FM_INPUT_ACTION_READY;ev->action=actions[i];
    ev->item_index=ui->context_index;
    (void)nusantara_arm64_fm_interaction_close_context_v1(ui);
    return NUSANTARA_ARM64_FM_OK;
   }
  } else if(inside(x,y,mx+4,my+4,212u,26u)) {
   nusantara_arm64_fm_status_t st=nusantara_arm64_fm_interaction_request_delete_v1(ui);
   if(st==NUSANTARA_ARM64_FM_OK){ev->result=NUSANTARA_ARM64_FM_INPUT_ACTION_READY;ev->action=NUSANTARA_ARM64_FM_ACTION_DELETE;}
   return st;
  } else if(inside(x,y,mx,my,220u,58u)) {
   (void)nusantara_arm64_fm_interaction_close_context_v1(ui);return NUSANTARA_ARM64_FM_OK;
  }
  (void)nusantara_arm64_fm_interaction_close_context_v1(ui);
 }
 ww=sw-32u;content_w=ww-sidebar-1u;tile_w=(content_w-64u)/3u;
 for(i=0u;i<ui->controller->item_count&&i<6u;i++) {
  uint32_t col=(uint32_t)i%3u,row=(uint32_t)i/3u;
  int32_t left=(int32_t)(16u+sidebar+18u+col*(tile_w+8u));
  int32_t top=(int32_t)(36u+138u+row*116u);
  if(inside(x,y,left,top,tile_w,104u)) {
   nusantara_arm64_fm_status_t st=nusantara_arm64_fm_interaction_select_v1(ui,i,additive);
   if(st==NUSANTARA_ARM64_FM_OK){ev->result=NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED;ev->item_index=i;}
   return st;
  }
 }
 return NUSANTARA_ARM64_FM_OK;
}
