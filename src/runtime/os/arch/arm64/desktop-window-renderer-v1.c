/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-window-renderer-v1.h"
#include "desktop-text-renderer-v1.h"
#include "desktop-shell-scene-v1.h"
#include "file-manager-compositor-v1.h"

#include <stdint.h>
#define WIRE_RECORD_SIZE NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE
#define FILE_MANAGER_SCENE_CAPACITY (NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS + 512u)
static nusantara_arm64_fm_controller_t *fm_controller;
static nusantara_arm64_fm_interaction_t *fm_interaction;
static nusantara_arm64_fm_scroll_state_t *fm_scroll;
nusantara_arm64_window_renderer_status_t
nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(
 nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll) {
 if((controller==NULL)!=(interaction==NULL)||(controller==NULL)!=(scroll==NULL))
  return NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_ARGUMENT;
 fm_controller=controller;fm_interaction=interaction;fm_scroll=scroll;
 return NUSANTARA_ARM64_WINDOW_RENDERER_OK;
}
/* Scratch is static: the boot stack is intentionally limited to 16 KiB.
 * Renderer calls are serialized by the desktop runtime. */
static nusantara_arm64_desktop_draw_command_t
 file_manager_scene[FILE_MANAGER_SCENE_CAPACITY];
static size_t panjang_label(const char *s) {
 size_t n=0u;
 while(s[n]!='\0')++n;
 return n;
}
static const char *judul_aplikasi(uint32_t app_id) {
 switch(app_id) {
  case NUSANTARA_ARM64_APP_FILES:return "BERKAS";
  case NUSANTARA_ARM64_APP_BROWSER:return "PERAMBAN";
  case NUSANTARA_ARM64_APP_EDITOR:return "EDITOR";
  case NUSANTARA_ARM64_APP_TERMINAL:return "TERMINAL";
  case NUSANTARA_ARM64_APP_SETTINGS:return "PENGATURAN";
  default:return "";
 }
}
static int jendela_di_atas(const nusantara_arm64_window_v1_t *a,const nusantara_arm64_window_v1_t *b) {
 const int at=(a->flags&NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP)!=0u;
 const int bt=(b->flags&NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP)!=0u;
 if(at!=bt)return at>bt;
 if(a->z_order!=b->z_order)return a->z_order>b->z_order;
 return a->id>b->id;
}
static void tambah(nusantara_arm64_desktop_draw_command_t *c,size_t *n,
 int32_t x,int32_t y,uint32_t w,uint32_t h,uint8_t r,uint8_t g,uint8_t b) {
 nusantara_arm64_desktop_draw_command_t *v=&c[*n];
 v->kind=NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT;v->x=x;v->y=y;
 v->width=w;v->height=h;v->red=r;v->green=g;v->blue=b;v->alpha=0xffu;++*n;
}
nusantara_arm64_window_renderer_status_t
nusantara_arm64_desktop_window_renderer_build_v1(
 const nusantara_arm64_window_manager_v1_t *m,uint32_t workspace,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count) {
 const nusantara_arm64_window_v1_t *ordered[NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY];
 size_t visible=0u,count=0u,i,j,required=0u;
 if(!out_count||!m||!m->screen_width||!m->screen_height||(capacity&&!commands))
  return NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_ARGUMENT;
 *out_count=0u;
 for(i=0u;i<NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY;i++) {
  const nusantara_arm64_window_v1_t *w=&m->windows[i];
  if(!w->id||w->workspace!=workspace||w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED)continue;
  if(w->state!=NUSANTARA_ARM64_WINDOW_NORMAL&&w->state!=NUSANTARA_ARM64_WINDOW_MAXIMIZED)
   return NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_GEOMETRY;
  if(w->x<0||w->y<0||!w->width||!w->height||
     (uint32_t)w->x>=m->screen_width||(uint32_t)w->y>=m->screen_height)
   return NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_GEOMETRY;
  ordered[visible++]=w;
 }
 for(i=1u;i<visible;i++) {
  const nusantara_arm64_window_v1_t *item=ordered[i];j=i;
  while(j>0u&&jendela_di_atas(ordered[j-1u],item)){ordered[j]=ordered[j-1u];--j;}
  ordered[j]=item;
 }
 for(i=0u;i<visible;i++) {
  required+=7u;
  if(ordered[i]->app_id==NUSANTARA_ARM64_APP_FILES)
   required+=FILE_MANAGER_SCENE_CAPACITY;
  else if(ordered[i]->title[0]!='\0'||ordered[i]->app_id!=NUSANTARA_ARM64_APP_UNKNOWN)
   required+=NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_LABEL_MAX_COMMANDS;
 }
 if(required>capacity)return NUSANTARA_ARM64_WINDOW_RENDERER_BUFFER_TOO_SMALL;
 for(i=0u;i<visible;i++) {
  const nusantara_arm64_window_v1_t *w=ordered[i];
  const int active=m->active_id==w->id;
  const uint32_t available_w=m->screen_width-(uint32_t)w->x;
  const uint32_t available_h=m->screen_height-(uint32_t)w->y;
  const uint32_t width=w->width<available_w?w->width:available_w;
  const uint32_t height=w->height<available_h?w->height:available_h;
  const uint32_t iw=width>2u?width-2u:0u;
  const uint32_t ih=height>2u?height-2u:0u;
  const uint32_t th=ih<24u?ih:24u;
  if(w->app_id==NUSANTARA_ARM64_APP_FILES) {
   size_t scene_count=0u,k;
   if(nusantara_arm64_file_manager_scene_build_v1(w->width,w->height,
      "RUMAH / DOKUMEN",file_manager_scene,
      NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,
      &scene_count)!=NUSANTARA_ARM64_DESKTOP_SHELL_OK)
    return NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_GEOMETRY;
   if(fm_controller&&fm_interaction&&fm_scroll) {
    const uint32_t content_height=w->height>32u?w->height-32u:0u;
    if(nusantara_arm64_file_manager_compositor_append_v1(w->width,
       content_height,fm_controller,fm_interaction,fm_scroll,
       file_manager_scene,FILE_MANAGER_SCENE_CAPACITY,&scene_count)!=
       NUSANTARA_ARM64_DESKTOP_SHELL_OK)
     return NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_GEOMETRY;
   }
   if(scene_count>capacity-count)
    return NUSANTARA_ARM64_WINDOW_RENDERER_BUFFER_TOO_SMALL;
   for(k=0u;k<scene_count;k++) {
    commands[count]=file_manager_scene[k];
    commands[count].x+=w->x;
    commands[count].y+=w->y;
    ++count;
   }
   continue;
  }
  if(available_w>2u&&available_h>2u) {
   const uint32_t sw=width<available_w-2u?width:available_w-2u;
   const uint32_t sh=height<available_h-2u?height:available_h-2u;
   if(sw&&sh)tambah(commands,&count,w->x+2,w->y+2,sw,sh,5u,9u,15u);
  }
  tambah(commands,&count,w->x,w->y,width,height,
   active?54u:104u,active?145u:124u,active?220u:145u);
  if(iw&&ih) {
   tambah(commands,&count,w->x+1,w->y+1,iw,ih,27u,39u,55u);
   if(th)tambah(commands,&count,w->x+1,w->y+1,iw,th,
    active?34u:57u,active?91u:75u,active?145u:91u);
   if(th>=18u&&w->app_id!=NUSANTARA_ARM64_APP_UNKNOWN) {
    const char *caption=w->title[0]!='\0'?w->title:judul_aplikasi(w->app_id);
    size_t caption_length=panjang_label(caption),glyph_count=0u,k;
    nusantara_arm64_desktop_draw_command_t glyphs[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_LABEL_MAX_COMMANDS];
    if(caption_length&&width>=caption_length*NUSANTARA_ARM64_DESKTOP_TEXT_ADVANCE+70u&&
       nusantara_arm64_desktop_text_build_v1(caption,w->x+8,w->y+8,1u,
        245u,248u,252u,255u,glyphs,
        NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_LABEL_MAX_COMMANDS,&glyph_count)==NUSANTARA_ARM64_TEXT_OK) {
     if(glyph_count>capacity-count)
      return NUSANTARA_ARM64_WINDOW_RENDERER_BUFFER_TOO_SMALL;
     for(k=0u;k<glyph_count;k++)commands[count+k]=glyphs[k];
     count+=glyph_count;
    }
   }
  }
  if(width>=64u&&th>=18u) {
   const int32_t by=w->y+5;
   tambah(commands,&count,w->x+(int32_t)width-54,by,14u,14u,220u,180u,70u);
   tambah(commands,&count,w->x+(int32_t)width-36,by,14u,14u,90u,170u,220u);
   tambah(commands,&count,w->x+(int32_t)width-18,by,14u,14u,220u,70u,70u);
  }
 }
 *out_count=count;return NUSANTARA_ARM64_WINDOW_RENDERER_OK;
}
static void tulis_u32(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
/* The boot kernel currently has a 16 KiB stack. Keep the bounded render
 * scratch buffers in BSS instead of allocating >200 KiB on that stack.
 * Runtime/renderer calls must remain serialized while these buffers are used. */
static nusantara_arm64_desktop_draw_command_t
 renderer_commands[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS];
static uint8_t renderer_wire[
 NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS*WIRE_RECORD_SIZE];

nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_window_renderer_render_v1(
 nusantara_arm64_desktop_session_v1_t *session,const nusantara_arm64_fdt_framebuffer_t *fb,
 const nusantara_arm64_framebuffer_window_mapping_t *mapping,
 const nusantara_arm64_window_manager_v1_t *manager,uint32_t workspace,
 nusantara_arm64_desktop_bridge_result_t *result) {
 nusantara_arm64_desktop_draw_command_t *commands=renderer_commands;
 uint8_t *wire=renderer_wire;
 size_t count=0u,i;
 nusantara_arm64_window_renderer_status_t st;
 if(!result)return NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
 result->commands_processed=0u;result->pixels_written=0u;
 result->surface_status=NUSANTARA_ARM64_NATIVE_SURFACE_OK;
 if(!session||!fb||!mapping||!manager)return NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
 st=nusantara_arm64_desktop_window_renderer_build_v1(manager,workspace,commands,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count);
 if(st!=NUSANTARA_ARM64_WINDOW_RENDERER_OK)return NUSANTARA_ARM64_DESKTOP_SESSION_WIRE_ERROR;
 for(i=0u;i<count;i++) {
  uint8_t *p=wire+i*WIRE_RECORD_SIZE;
  const nusantara_arm64_desktop_draw_command_t *c=&commands[i];
  tulis_u32(p,c->kind);tulis_u32(p+4u,(uint32_t)c->x);tulis_u32(p+8u,(uint32_t)c->y);
  tulis_u32(p+12u,c->width);tulis_u32(p+16u,c->height);
  p[20]=c->red;p[21]=c->green;p[22]=c->blue;p[23]=c->alpha;
 }
 return nusantara_arm64_desktop_session_submit_v1(session,fb,mapping,wire,
  count*WIRE_RECORD_SIZE,count,result);
}
