/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-input-v1.h"
#include "file-manager-grid-v1.h"
static int inside(int32_t x,int32_t y,int32_t left,int32_t top,uint32_t w,uint32_t h) {
 return x>=left&&y>=top&&(uint32_t)(x-left)<w&&(uint32_t)(y-top)<h;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_pointer_release_scrolled_v1(
 nusantara_arm64_fm_interaction_t *ui,uint32_t sw,uint32_t sh,
 int32_t x,int32_t y,int additive,size_t first_item,nusantara_arm64_fm_input_event_t *ev) {
 size_t i;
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
 {
  nusantara_arm64_fm_grid_layout_t layout;
  size_t hit=0u;
  uint32_t grid_width=sw>212u?sw-212u:0u;
  uint32_t grid_height=sh>138u?sh-138u:0u;
  if(nusantara_arm64_fm_grid_layout_build_v1(grid_width,grid_height,
       ui->controller->item_count,first_item,&layout)==NUSANTARA_ARM64_FM_GRID_OK &&
     x>=212&&y>=138 &&
     nusantara_arm64_fm_grid_hit_test_v1(&layout,x-212,y-138,&hit)==NUSANTARA_ARM64_FM_GRID_OK) {
   nusantara_arm64_fm_status_t st=nusantara_arm64_fm_interaction_select_v1(ui,hit,additive);
   if(st==NUSANTARA_ARM64_FM_OK){ev->result=NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED;ev->item_index=hit;}
   return st;
  }
 }
 return NUSANTARA_ARM64_FM_OK;
}

nusantara_arm64_fm_status_t nusantara_arm64_fm_pointer_release_v1(
 nusantara_arm64_fm_interaction_t *ui,uint32_t sw,uint32_t sh,
 int32_t x,int32_t y,int additive,nusantara_arm64_fm_input_event_t *ev) {
 return nusantara_arm64_fm_pointer_release_scrolled_v1(ui,sw,sh,x,y,additive,0u,ev);
}
