/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-taskbar-v1.h"
#include "desktop-text-renderer-v1.h"
#include <string.h>
static size_t panjang_label(const char *s) { size_t n=0u; while(s[n]!='\0')++n; return n; }
static void warna_ikon(uint32_t app_id,uint8_t *r,uint8_t *g,uint8_t *b) {
 switch(app_id) {
  case NUSANTARA_ARM64_APP_FILES:*r=72u;*g=148u;*b=220u;break;
  case NUSANTARA_ARM64_APP_BROWSER:*r=64u;*g=184u;*b=142u;break;
  case NUSANTARA_ARM64_APP_EDITOR:*r=196u;*g=142u;*b=72u;break;
  case NUSANTARA_ARM64_APP_TERMINAL:*r=126u;*g=112u;*b=196u;break;
  case NUSANTARA_ARM64_APP_SETTINGS:*r=142u;*g=154u;*b=170u;break;
  default:*r=104u;*g=116u;*b=132u;break;
 }
}
static void gambar_ikon_aplikasi(nusantara_arm64_desktop_draw_command_t *commands,size_t *count,int32_t x,int32_t y,uint32_t app_id,uint8_t r,uint8_t g,uint8_t b) {
 const uint8_t putih=245u;
 switch(app_id) {
  case NUSANTARA_ARM64_APP_FILES:
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y,5u,3u,r,g,b,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y+3,10u,7u,r,g,b,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+2,y+6,6u,1u,putih,putih,putih,255u};
   break;
  case NUSANTARA_ARM64_APP_BROWSER:
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y,10u,10u,r,g,b,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+1,y+2,8u,1u,putih,putih,putih,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+2,y+5,3u,3u,putih,putih,putih,255u};
   break;
  case NUSANTARA_ARM64_APP_EDITOR:
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+1,y,8u,10u,putih,putih,putih,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+3,y+3,4u,1u,r,g,b,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+3,y+6,4u,1u,r,g,b,255u};
   break;
  case NUSANTARA_ARM64_APP_TERMINAL:
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y,10u,10u,r,g,b,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+2,y+3,2u,1u,putih,putih,putih,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+4,y+5,2u,1u,putih,putih,putih,255u};
   break;
  case NUSANTARA_ARM64_APP_SETTINGS:
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+3,y,4u,10u,r,g,b,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y+3,10u,4u,r,g,b,255u};
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x+3,y+3,4u,4u,putih,putih,putih,255u};
   break;
  default:
   commands[(*count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,x,y,10u,10u,r,g,b,255u};
   break;
 }
}
const char *nusantara_arm64_desktop_taskbar_app_label_v1(uint32_t app_id) {
 switch(app_id) {
  case NUSANTARA_ARM64_APP_FILES:return "BERKAS";
  case NUSANTARA_ARM64_APP_BROWSER:return "PERAMBAN";
  case NUSANTARA_ARM64_APP_EDITOR:return "EDITOR";
  case NUSANTARA_ARM64_APP_TERMINAL:return "TERMINAL";
  case NUSANTARA_ARM64_APP_SETTINGS:return "SETELAN";
  default:return "APLIKASI";
 }
}
static void hitung_geometri(size_t n,uint32_t screen_width,uint32_t *out_start,uint32_t *out_width,uint32_t *out_gap) {
 uint32_t start=NUSANTARA_ARM64_DESKTOP_TASKBAR_LAUNCHER_WIDTH+8u;
 uint32_t usable=screen_width>start?screen_width-start:0u;
 uint32_t gap=0u,width=0u;
 if(n>1u&&usable>0u) { gap=usable/(uint32_t)(n-1u); if(gap>NUSANTARA_ARM64_DESKTOP_TASKBAR_ITEM_GAP)gap=NUSANTARA_ARM64_DESKTOP_TASKBAR_ITEM_GAP; }
 if(n>0u&&usable>gap*(uint32_t)(n-1u)) width=(usable-gap*(uint32_t)(n-1u))/(uint32_t)n;
 if(width>148u)width=148u;
 *out_start=start;*out_width=width;*out_gap=gap;
}
static size_t kumpulkan(const nusantara_arm64_window_manager_v1_t *m,uint32_t ws,const nusantara_arm64_window_v1_t **items) {
 size_t i,n=0u; for(i=0u;i<NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY;i++) { const nusantara_arm64_window_v1_t *w=&m->windows[i]; if(w->id&&w->workspace==ws)items[n++]=w; } return n;
}
static size_t hitung_terlihat(const nusantara_arm64_window_manager_v1_t *m,size_t total) {
 uint32_t start=NUSANTARA_ARM64_DESKTOP_TASKBAR_LAUNCHER_WIDTH+8u;
 uint32_t usable=m->screen_width>start?m->screen_width-start:0u;
 size_t visible=(size_t)(usable/(NUSANTARA_ARM64_DESKTOP_TASKBAR_MIN_ITEM_WIDTH+NUSANTARA_ARM64_DESKTOP_TASKBAR_ITEM_GAP));
 if(visible==0u&&usable>0u)visible=1u;
 if(visible>total)visible=total;
 return visible;
}
static size_t hitung_terlihat_gulir(const nusantara_arm64_window_manager_v1_t *m,size_t total) {
 size_t visible=hitung_terlihat(m,total);
 if(total>visible&&m->screen_width>=48u) {
  nusantara_arm64_window_manager_v1_t reduced=*m;
  reduced.screen_width-=48u;
  visible=hitung_terlihat(&reduced,total);
 }
 return visible;
}
nusantara_arm64_desktop_taskbar_status_t nusantara_arm64_desktop_taskbar_build_v1(const nusantara_arm64_window_manager_v1_t *m,uint32_t ws,nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count) {
 const nusantara_arm64_window_v1_t *items[NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY];
 size_t n,i,count=0u;uint32_t y,start,item_width,item_gap;
 if(!m||!out_count||!m->screen_width||!m->screen_height||(capacity&&!commands))return NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT;
 *out_count=0u;n=kumpulkan(m,ws,items);
 if(capacity<4u+n*(5u+NUSANTARA_ARM64_DESKTOP_TASKBAR_LABEL_MAX_COMMANDS))return NUSANTARA_ARM64_DESKTOP_TASKBAR_BUFFER_TOO_SMALL;
 y=m->screen_height>NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT?m->screen_height-NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT:0u;
 commands[count++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,0,(int32_t)y,m->screen_width,m->screen_height-y,20u,25u,34u,255u};
 commands[count++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,15,(int32_t)(y+11u),18u,18u,72u,148u,220u,255u};
 commands[count++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,19,(int32_t)(y+15u),10u,10u,245u,248u,252u,255u};
 commands[count++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,22,(int32_t)(y+18u),4u,4u,72u,148u,220u,255u};
 if(n) {
  hitung_geometri(n,m->screen_width,&start,&item_width,&item_gap);
  if(item_width==0u){*out_count=count;return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;}
  for(i=0u;i<n;i++) {
   const nusantara_arm64_window_v1_t *w=items[i];uint32_t x=start+(uint32_t)i*(item_width+item_gap);
   uint32_t maxw=m->screen_width>x?m->screen_width-x:0u,bw=item_width<maxw?item_width:maxw;
   uint8_t red=w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED?92u:(w->id==m->active_id?62u:70u);
   uint8_t green=w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED?96u:(w->id==m->active_id?130u:78u);
   uint8_t blue=w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED?108u:(w->id==m->active_id?190u:94u);
   if(!bw)break;
   commands[count++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)x,(int32_t)(y+6u),bw,m->screen_height-y>12u?m->screen_height-y-12u:1u,red,green,blue,255u};
   {
    const char *caption=w->title[0]!='\0'?w->title:nusantara_arm64_desktop_taskbar_app_label_v1(w->app_id);
    size_t caption_length=panjang_label(caption),glyph_count=0u,j;
    uint8_t icon_r,icon_g,icon_b;
    nusantara_arm64_desktop_draw_command_t glyphs[NUSANTARA_ARM64_DESKTOP_TASKBAR_LABEL_MAX_COMMANDS];
    warna_ikon(w->app_id,&icon_r,&icon_g,&icon_b);
    if(bw>=16u)gambar_ikon_aplikasi(commands,&count,(int32_t)(x+4u),(int32_t)(y+12u),w->app_id,icon_r,icon_g,icon_b);
    if(bw>=caption_length*NUSANTARA_ARM64_DESKTOP_TEXT_ADVANCE+24u&&nusantara_arm64_desktop_text_build_v1(caption,(int32_t)(x+18u),(int32_t)(y+16u),1u,245u,248u,252u,255u,glyphs,NUSANTARA_ARM64_DESKTOP_TASKBAR_LABEL_MAX_COMMANDS,&glyph_count)==NUSANTARA_ARM64_TEXT_OK) {
     if(glyph_count>capacity-count)return NUSANTARA_ARM64_DESKTOP_TASKBAR_BUFFER_TOO_SMALL;
     for(j=0u;j<glyph_count;j++) { commands[count+j]=glyphs[j]; }
     count+=glyph_count;
    }
   }
   if(w->id==m->active_id&&w->state!=NUSANTARA_ARM64_WINDOW_MINIMIZED)
    commands[count++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)(x+4u),(int32_t)(y+35u),bw>8u?bw-8u:1u,2u,72u,148u,220u,255u};
   else if(w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED) {
    uint32_t dw=bw<4u?bw:4u,dx=x+(bw-dw)/2u;
    commands[count++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)dx,(int32_t)(y+34u),dw,4u,235u,184u,72u,255u};
   } else commands[count++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)(x+4u),(int32_t)(y+35u),bw>8u?bw-8u:1u,1u,70u,78u,94u,255u};
  }
 }
 *out_count=count;return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;
}
nusantara_arm64_desktop_taskbar_status_t nusantara_arm64_desktop_taskbar_activate_at_v1(nusantara_arm64_window_manager_v1_t *m,uint32_t ws,int32_t x,int32_t y,uint32_t *out_id) {
 const nusantara_arm64_window_v1_t *items[NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY];size_t n,i;uint32_t by,start,iw,gap;
 if(!m||!out_id||!m->screen_width||!m->screen_height)return NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT;
 *out_id=0u;by=m->screen_height>NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT?m->screen_height-NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT:0u;
 if(x<(int32_t)NUSANTARA_ARM64_DESKTOP_TASKBAR_LAUNCHER_WIDTH+8||y<(int32_t)by+6||y>=(int32_t)m->screen_height-6||x>=(int32_t)m->screen_width)return NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND;
 n=kumpulkan(m,ws,items);if(!n)return NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND;
 hitung_geometri(n,m->screen_width,&start,&iw,&gap);if(!iw)return NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND;
 for(i=0u;i<n;i++){uint32_t left=start+(uint32_t)i*(iw+gap),right=left+iw;if((uint32_t)x>=left&&(uint32_t)x<right){nusantara_arm64_window_status_t st=items[i]->state==NUSANTARA_ARM64_WINDOW_MINIMIZED?nusantara_arm64_window_restore_v1(m,items[i]->id):nusantara_arm64_window_focus_v1(m,items[i]->id);if(st!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_DESKTOP_TASKBAR_WINDOW_ERROR;*out_id=items[i]->id;return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;}}
 return NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND;
}
nusantara_arm64_desktop_taskbar_status_t
nusantara_arm64_desktop_taskbar_scroll_init_v1(nusantara_arm64_desktop_taskbar_scroll_v1_t *s) {
 if(!s)return NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT;
 s->first_visible=0u;s->visible_count=0u;s->total_count=0u;
 return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;
}
static nusantara_arm64_desktop_taskbar_status_t siapkan_tampilan(const nusantara_arm64_window_manager_v1_t *m,uint32_t ws,nusantara_arm64_desktop_taskbar_scroll_v1_t *s,nusantara_arm64_window_manager_v1_t *view,const nusantara_arm64_window_v1_t **items){
 size_t total,visible,i;
 if(!m||!s||!view||!m->screen_width||!m->screen_height)return NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT;
 total=kumpulkan(m,ws,items);
 visible=hitung_terlihat_gulir(m,total);
 *view=*m;
 if(total>visible&&m->screen_width>=48u)view->screen_width=m->screen_width-48u;
 if(s->first_visible>total-visible)s->first_visible=total-visible;
 memset(view->windows,0,sizeof(view->windows));
 for(i=0u;i<visible;i++)view->windows[i]=*items[s->first_visible+i];
 s->visible_count=visible;s->total_count=total;
 return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;
}
nusantara_arm64_desktop_taskbar_status_t nusantara_arm64_desktop_taskbar_scroll_by_v1(nusantara_arm64_desktop_taskbar_scroll_v1_t *s,const nusantara_arm64_window_manager_v1_t *m,uint32_t ws,int32_t delta){
 const nusantara_arm64_window_v1_t *items[NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY];size_t total,visible,max_first;
 if(!s||!m||!m->screen_width)return NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT;
 total=kumpulkan(m,ws,items);visible=hitung_terlihat_gulir(m,total);max_first=total-visible;
 if(s->first_visible>max_first)s->first_visible=max_first;
 if(delta<0) {
  size_t amount=(size_t)(-(int64_t)delta);
  s->first_visible=amount>s->first_visible?0u:s->first_visible-amount;
 } else {
  size_t amount=(size_t)delta;
  s->first_visible=amount>max_first-s->first_visible?max_first:s->first_visible+amount;
 }
 s->visible_count=visible;s->total_count=total;
 return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;
}
nusantara_arm64_desktop_taskbar_status_t nusantara_arm64_desktop_taskbar_build_scrolled_v1(const nusantara_arm64_window_manager_v1_t *m,uint32_t ws,const nusantara_arm64_desktop_taskbar_scroll_v1_t *state,nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count){
 nusantara_arm64_desktop_taskbar_scroll_v1_t s; nusantara_arm64_window_manager_v1_t view;const nusantara_arm64_window_v1_t *items[NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY];nusantara_arm64_desktop_taskbar_status_t st;
 if(!state)return NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT;
 s=*state;
 st=siapkan_tampilan(m,ws,&s,&view,items);
 if(st!=NUSANTARA_ARM64_DESKTOP_TASKBAR_OK)return st;
 if(s.total_count>s.visible_count) {
  uint32_t y=m->screen_height>NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT?m->screen_height-NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT:0u;
  uint32_t right=m->screen_width;
  if(right>=48u) {
   if(capacity<5u)return NUSANTARA_ARM64_DESKTOP_TASKBAR_BUFFER_TOO_SMALL;
   st=nusantara_arm64_desktop_taskbar_build_v1(&view,ws,commands,capacity-5u,out_count);
   if(st!=NUSANTARA_ARM64_DESKTOP_TASKBAR_OK)return st;
   if(*out_count)commands[0].width=right;
   commands[(*out_count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)(right-40u),(int32_t)(y+10u),16u,20u,48u,58u,74u,255u};
   commands[(*out_count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)(right-20u),(int32_t)(y+10u),16u,20u,48u,58u,74u,255u};
   commands[(*out_count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)(right-39u),(int32_t)(y+18u),6u,3u,235u,240u,248u,255u};
   commands[(*out_count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)(right-19u),(int32_t)(y+18u),6u,3u,235u,240u,248u,255u};
   {
    uint32_t track_width=right-48u;
    uint32_t thumb_width=(uint32_t)((uint64_t)track_width*s.visible_count/s.total_count);
    uint32_t max_first=(uint32_t)(s.total_count-s.visible_count);
    uint32_t thumb_x=4u;
    if(thumb_width<4u)thumb_width=4u;
    if(thumb_width>track_width)thumb_width=track_width;
    if(track_width>thumb_width)
     thumb_x+=(uint32_t)((uint64_t)(track_width-thumb_width)*s.first_visible/(max_first?max_first:1u));
    commands[(*out_count)++]=(nusantara_arm64_desktop_draw_command_t){NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,(int32_t)thumb_x,(int32_t)(y+37u),thumb_width,2u,72u,148u,220u,255u};
   }
  } else {
   st=nusantara_arm64_desktop_taskbar_build_v1(&view,ws,commands,capacity,out_count);
   if(st!=NUSANTARA_ARM64_DESKTOP_TASKBAR_OK)return st;
  }
  return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;
 }
 return nusantara_arm64_desktop_taskbar_build_v1(&view,ws,commands,capacity,out_count);
}
nusantara_arm64_desktop_taskbar_status_t
nusantara_arm64_desktop_taskbar_scroll_control_hit_test_v1(const nusantara_arm64_window_manager_v1_t *m,const nusantara_arm64_desktop_taskbar_scroll_v1_t *s,int32_t x,int32_t y,int *direction) {
 uint32_t bar_y;
 if(!m||!s||!direction||!m->screen_width||!m->screen_height)return NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT;
 *direction=0;
 if(s->total_count<=s->visible_count||m->screen_width<48u)return NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND;
 bar_y=m->screen_height>NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT?m->screen_height-NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT:0u;
 if(y<(int32_t)(bar_y+10u)||y>=(int32_t)(bar_y+30u)||x<0||x>=(int32_t)m->screen_width)return NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND;
 if((uint32_t)x>=m->screen_width-40u&&(uint32_t)x<m->screen_width-24u) {*direction=-1;return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;}
 if((uint32_t)x>=m->screen_width-20u) {*direction=1;return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;}
 return NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND;
}
nusantara_arm64_desktop_taskbar_status_t nusantara_arm64_desktop_taskbar_activate_scrolled_at_v1(nusantara_arm64_window_manager_v1_t *m,uint32_t ws,nusantara_arm64_desktop_taskbar_scroll_v1_t *state,int32_t x,int32_t y,uint32_t *out_id){
 nusantara_arm64_window_manager_v1_t view;const nusantara_arm64_window_v1_t *items[NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY];nusantara_arm64_desktop_taskbar_status_t st;uint32_t id=0u;
 if(!state||!out_id)return NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT;
 st=siapkan_tampilan(m,ws,state,&view,items);
 if(st!=NUSANTARA_ARM64_DESKTOP_TASKBAR_OK)return st;
 st=nusantara_arm64_desktop_taskbar_activate_at_v1(&view,ws,x,y,&id);if(st!=NUSANTARA_ARM64_DESKTOP_TASKBAR_OK)return st;
 {const nusantara_arm64_window_v1_t *w=nusantara_arm64_window_get_v1(m,id);nusantara_arm64_window_status_t ws_status;if(!w)return NUSANTARA_ARM64_DESKTOP_TASKBAR_WINDOW_ERROR;ws_status=w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED?nusantara_arm64_window_restore_v1(m,id):nusantara_arm64_window_focus_v1(m,id);if(ws_status!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_DESKTOP_TASKBAR_WINDOW_ERROR;}
 *out_id=id;return NUSANTARA_ARM64_DESKTOP_TASKBAR_OK;
}
