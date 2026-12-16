/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-keyboard-controller-v1.h"
#include <stddef.h>
static int di_atas(const nusantara_arm64_window_v1_t *a,
 const nusantara_arm64_window_v1_t *b) {
 const int atop=(a->flags&NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP)!=0u;
 const int btop=(b->flags&NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP)!=0u;
 if(atop!=btop)return atop>btop;
 return a->z_order>b->z_order;
}
static nusantara_arm64_window_v1_t *cari_aktif(
 nusantara_arm64_window_manager_v1_t *m,uint32_t workspace) {
 size_t i;
 for(i=0u;i<NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY;i++) {
  nusantara_arm64_window_v1_t *w=&m->windows[i];
  if(w->id==m->active_id&&w->workspace==workspace&&
     w->state!=NUSANTARA_ARM64_WINDOW_MINIMIZED)return w;
 }
 return 0;
}
static nusantara_arm64_window_status_t fokus_berikutnya(
 nusantara_arm64_window_manager_v1_t *m,uint32_t workspace) {
 const nusantara_arm64_window_v1_t *active=cari_aktif(m,workspace);
 nusantara_arm64_window_v1_t *after=0,*first=0;
 size_t i;
 for(i=0u;i<NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY;i++) {
  nusantara_arm64_window_v1_t *w=&m->windows[i];
  if(!w->id||w->workspace!=workspace||w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED)
   continue;
  if(!first||di_atas(w,first))first=w;
  if(active&&di_atas(active,w)&&(!after||di_atas(w,after)))after=w;
 }
 if(!after)after=(nusantara_arm64_window_v1_t *)first;
 if(!after)return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
 return nusantara_arm64_window_focus_v1(m,after->id);
}
nusantara_arm64_keyboard_status_t
nusantara_arm64_keyboard_controller_init_v1(
 nusantara_arm64_keyboard_controller_v1_t *c,uint32_t workspace) {
 if(!c)return NUSANTARA_ARM64_KEYBOARD_INVALID_ARGUMENT;
 c->workspace=workspace;c->last_key=0u;c->handled_shortcuts=0u;
 return NUSANTARA_ARM64_KEYBOARD_OK;
}
nusantara_arm64_keyboard_status_t
nusantara_arm64_keyboard_controller_dispatch_v1(
 nusantara_arm64_keyboard_controller_v1_t *c,
 nusantara_arm64_window_manager_v1_t *m,
 nusantara_arm64_keyboard_event_type_t type,uint32_t key,uint32_t modifiers) {
 nusantara_arm64_window_v1_t *active;
 nusantara_arm64_window_status_t ws;
 if(!c||!m)return NUSANTARA_ARM64_KEYBOARD_INVALID_ARGUMENT;
 if(type!=NUSANTARA_ARM64_KEYBOARD_KEY_DOWN&&
    type!=NUSANTARA_ARM64_KEYBOARD_KEY_UP)
  return NUSANTARA_ARM64_KEYBOARD_INVALID_ARGUMENT;
 c->last_key=key;
 if(type==NUSANTARA_ARM64_KEYBOARD_KEY_UP)return NUSANTARA_ARM64_KEYBOARD_OK;
 c->handled_shortcuts=0u;
 if((modifiers&NUSANTARA_ARM64_MOD_ALT)!=0u&&key==NUSANTARA_ARM64_KEY_TAB) {
  ws=fokus_berikutnya(m,c->workspace);
  if(ws==NUSANTARA_ARM64_WINDOW_NOT_FOUND)return NUSANTARA_ARM64_KEYBOARD_OK;
  if(ws!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_KEYBOARD_WINDOW_ERROR;
  c->handled_shortcuts=1u;return NUSANTARA_ARM64_KEYBOARD_OK;
 }
 active=cari_aktif(m,c->workspace);
 if(!active)return NUSANTARA_ARM64_KEYBOARD_OK;
 if((modifiers&NUSANTARA_ARM64_MOD_ALT)!=0u&&key==NUSANTARA_ARM64_KEY_F4) {
  ws=nusantara_arm64_window_close_v1(m,active->id);
  if(ws!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_KEYBOARD_WINDOW_ERROR;
  c->handled_shortcuts=1u;return NUSANTARA_ARM64_KEYBOARD_OK;
 }
 if((modifiers&NUSANTARA_ARM64_MOD_SUPER)!=0u&&key==NUSANTARA_ARM64_KEY_ARROW_UP) {
  ws=nusantara_arm64_window_maximize_v1(m,active->id);
  if(ws!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_KEYBOARD_WINDOW_ERROR;
  c->handled_shortcuts=1u;return NUSANTARA_ARM64_KEYBOARD_OK;
 }
 if((modifiers&NUSANTARA_ARM64_MOD_SUPER)!=0u&&key==NUSANTARA_ARM64_KEY_ARROW_DOWN) {
  if(active->state==NUSANTARA_ARM64_WINDOW_MAXIMIZED)
   ws=nusantara_arm64_window_restore_v1(m,active->id);
  else ws=nusantara_arm64_window_minimize_v1(m,active->id);
  if(ws!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_KEYBOARD_WINDOW_ERROR;
  c->handled_shortcuts=1u;return NUSANTARA_ARM64_KEYBOARD_OK;
 }
 return NUSANTARA_ARM64_KEYBOARD_OK;
}
