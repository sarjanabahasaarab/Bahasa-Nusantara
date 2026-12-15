/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-event-bridge-v1.h"
static nusantara_arm64_fm_dialog_input_kind_t dialog_kind(
 nusantara_arm64_fm_bridge_event_kind_t kind) {
 switch(kind) {
  case NUSANTARA_ARM64_FM_BRIDGE_CHARACTER:return NUSANTARA_ARM64_FM_DIALOG_CHARACTER;
  case NUSANTARA_ARM64_FM_BRIDGE_BACKSPACE:return NUSANTARA_ARM64_FM_DIALOG_BACKSPACE;
  case NUSANTARA_ARM64_FM_BRIDGE_ENTER:return NUSANTARA_ARM64_FM_DIALOG_ENTER;
  case NUSANTARA_ARM64_FM_BRIDGE_ESCAPE:return NUSANTARA_ARM64_FM_DIALOG_ESCAPE;
  default:return NUSANTARA_ARM64_FM_DIALOG_POINTER;
 }
}
nusantara_arm64_fm_bridge_status_t nusantara_arm64_fm_event_bridge_init_v1(
 nusantara_arm64_fm_event_bridge_t *b,nusantara_arm64_fm_interaction_t *ui,
 nusantara_arm64_fm_dialogs_t *d) {
 if(!b||!ui||!ui->controller||!d||d->controller!=ui->controller)
  return NUSANTARA_ARM64_FM_BRIDGE_INVALID_ARGUMENT;
 b->interaction=ui;b->dialogs=d;
 nusantara_arm64_fm_dialog_input_init_v1(&b->dialog_input);
 b->scroll=(nusantara_arm64_fm_scroll_state_t){0};
 b->scroll_initialized=0;b->touch_active=0;b->scrollbar_dragging=0;
 b->touch_last_y=0;b->scrollbar_grab_offset=0u;b->first_item=0u;
 return NUSANTARA_ARM64_FM_BRIDGE_OK;
}
nusantara_arm64_fm_bridge_status_t nusantara_arm64_fm_event_bridge_dispatch_v1(
 nusantara_arm64_fm_event_bridge_t *b,uint32_t sw,uint32_t sh,
 const nusantara_arm64_fm_bridge_event_t *ev,nusantara_arm64_fm_bridge_result_t *out) {
 if(!b||!b->interaction||!b->dialogs||!ev||!out||sw<640u||sh<480u)
  return NUSANTARA_ARM64_FM_BRIDGE_INVALID_ARGUMENT;
 *out=NUSANTARA_ARM64_FM_BRIDGE_IGNORED;
 if(b->dialogs->open) {
  nusantara_arm64_fm_dialog_input_event_t de;
  nusantara_arm64_fm_dialog_input_result_t dr=NUSANTARA_ARM64_FM_DIALOG_INPUT_IGNORED;
  nusantara_arm64_fm_dialog_status_t ds;
  if(ev->kind==NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE)
   de=(nusantara_arm64_fm_dialog_input_event_t){NUSANTARA_ARM64_FM_DIALOG_POINTER,ev->x,ev->y,0};
  else if(ev->kind>=NUSANTARA_ARM64_FM_BRIDGE_CHARACTER&&ev->kind<=NUSANTARA_ARM64_FM_BRIDGE_ESCAPE)
   de=(nusantara_arm64_fm_dialog_input_event_t){dialog_kind(ev->kind),0,0,ev->character};
  else return NUSANTARA_ARM64_FM_BRIDGE_INVALID_ARGUMENT;
  ds=nusantara_arm64_fm_dialog_input_dispatch_v1(&b->dialog_input,b->dialogs,sw,sh,&de,&dr);
  if(ds!=NUSANTARA_ARM64_FM_DIALOG_OK)return NUSANTARA_ARM64_FM_BRIDGE_DIALOG_ERROR;
  if(dr==NUSANTARA_ARM64_FM_DIALOG_INPUT_EDITED)*out=NUSANTARA_ARM64_FM_BRIDGE_DIALOG_EDITED;
  else if(dr==NUSANTARA_ARM64_FM_DIALOG_INPUT_CONFIRMED)*out=NUSANTARA_ARM64_FM_BRIDGE_DIALOG_CONFIRMED;
  else if(dr==NUSANTARA_ARM64_FM_DIALOG_INPUT_CANCELLED)*out=NUSANTARA_ARM64_FM_BRIDGE_DIALOG_CANCELLED;
  return NUSANTARA_ARM64_FM_BRIDGE_OK;
 }
 if(ev->kind!=NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE)
  return NUSANTARA_ARM64_FM_BRIDGE_OK;
 {
  nusantara_arm64_fm_input_event_t ie;
  nusantara_arm64_fm_status_t st=nusantara_arm64_fm_pointer_release_v1(
   b->interaction,sw,sh,ev->x,ev->y,ev->additive,b->first_item,&ie);
  if(st!=NUSANTARA_ARM64_FM_OK)return NUSANTARA_ARM64_FM_BRIDGE_INPUT_ERROR;
  if(ie.result==NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED) {
   (void)nusantara_arm64_fm_controller_select_v1(b->interaction->controller,ie.item_index);
   *out=NUSANTARA_ARM64_FM_BRIDGE_SELECTION_CHANGED;
  } else if(ie.result==NUSANTARA_ARM64_FM_INPUT_ACTION_READY&&
      (ie.action==NUSANTARA_ARM64_FM_ACTION_COPY||
       ie.action==NUSANTARA_ARM64_FM_ACTION_MOVE||
       ie.action==NUSANTARA_ARM64_FM_ACTION_RENAME)) {
   if(nusantara_arm64_fm_controller_select_v1(b->interaction->controller,ie.item_index)!=NUSANTARA_ARM64_FM_OK||
      nusantara_arm64_fm_dialog_begin_v1(b->dialogs,ie.action)!=NUSANTARA_ARM64_FM_DIALOG_OK)
    return NUSANTARA_ARM64_FM_BRIDGE_DIALOG_ERROR;
   b->dialog_input.field_focused=0;
   *out=NUSANTARA_ARM64_FM_BRIDGE_DIALOG_OPENED;
  } else if(ie.result==NUSANTARA_ARM64_FM_INPUT_DELETE_CANCELLED)
   *out=NUSANTARA_ARM64_FM_BRIDGE_DELETE_CANCELLED;
  else if(ie.result==NUSANTARA_ARM64_FM_INPUT_DELETE_COMPLETED)
   *out=NUSANTARA_ARM64_FM_BRIDGE_DELETE_COMPLETED;
  else if(b->interaction->delete_confirmation_open)
   *out=NUSANTARA_ARM64_FM_BRIDGE_DELETE_CONFIRMATION;
 }
 return NUSANTARA_ARM64_FM_BRIDGE_OK;
}
