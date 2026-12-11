/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-shell-v1.h"
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#define RECORD_SIZE NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE
#define BATCH_COMMANDS 48u
#define BATCH_BYTES (BATCH_COMMANDS * RECORD_SIZE)
typedef struct shell_batch { uint8_t bytes[BATCH_BYTES]; size_t count; } shell_batch_t;
static void tulis_u32(uint8_t *p, uint32_t v) {
 p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void tambah_perintah(shell_batch_t *b,uint32_t kind,int32_t x,int32_t y,
 uint32_t w,uint32_t h,uint8_t r,uint8_t g,uint8_t bl) {
 uint8_t *p=b->bytes+b->count*RECORD_SIZE;
 tulis_u32(p,kind); tulis_u32(p+4u,(uint32_t)x); tulis_u32(p+8u,(uint32_t)y);
 tulis_u32(p+12u,w); tulis_u32(p+16u,h);
 p[20]=r; p[21]=g; p[22]=bl; p[23]=0xffu; b->count++;
}
static nusantara_arm64_desktop_session_status_t kirim(
 nusantara_arm64_desktop_session_v1_t *s,const nusantara_arm64_fdt_framebuffer_t *fb,
 const nusantara_arm64_framebuffer_window_mapping_t *m,shell_batch_t *b,
 nusantara_arm64_desktop_bridge_result_t *total) {
 nusantara_arm64_desktop_bridge_result_t one;
 nusantara_arm64_desktop_session_status_t st;
 if(!b->count)return NUSANTARA_ARM64_DESKTOP_SESSION_OK;
 st=nusantara_arm64_desktop_session_submit_v1(s,fb,m,b->bytes,
     b->count*RECORD_SIZE,b->count,&one);
 if(st!=NUSANTARA_ARM64_DESKTOP_SESSION_OK)return st;
 if(one.commands_processed>SIZE_MAX-total->commands_processed||
    one.pixels_written>SIZE_MAX-total->pixels_written)
  return NUSANTARA_ARM64_DESKTOP_SESSION_WIRE_ERROR;
 total->commands_processed+=one.commands_processed;
 total->pixels_written+=one.pixels_written;
 total->surface_status=one.surface_status; b->count=0u;
 return NUSANTARA_ARM64_DESKTOP_SESSION_OK;
}
static nusantara_arm64_desktop_session_status_t fill(
 nusantara_arm64_desktop_session_v1_t *s,const nusantara_arm64_fdt_framebuffer_t *fb,
 const nusantara_arm64_framebuffer_window_mapping_t *m,shell_batch_t *b,
 nusantara_arm64_desktop_bridge_result_t *total,int32_t x,int32_t y,
 uint32_t w,uint32_t h,uint8_t r,uint8_t g,uint8_t bl) {
 nusantara_arm64_desktop_session_status_t st;
 if(b->count==BATCH_COMMANDS){st=kirim(s,fb,m,b,total);if(st)return st;}
 tambah_perintah(b,2u,x,y,w,h,r,g,bl);
 return NUSANTARA_ARM64_DESKTOP_SESSION_OK;
}
static uint8_t glyph(char c,unsigned row) {
 static const uint8_t a[7]={14,17,17,31,17,17,17},b[7]={30,17,17,30,17,17,30};
 static const uint8_t d[7]={30,17,17,17,17,17,30},e[7]={31,16,16,30,16,16,31};
 static const uint8_t k[7]={17,18,20,24,20,18,17},n[7]={17,25,25,21,19,19,17};
 static const uint8_t o[7]={14,17,17,17,17,17,14},p[7]={30,17,17,30,16,16,16};
 static const uint8_t r[7]={30,17,17,30,20,18,17},ss[7]={15,16,16,14,1,1,30};
 static const uint8_t t[7]={31,4,4,4,4,4,4},u[7]={17,17,17,17,17,17,14};
 const uint8_t *g=0;
 switch(c){case 'A':g=a;break;case 'B':g=b;break;case 'D':g=d;break;
 case 'E':g=e;break;case 'K':g=k;break;case 'N':g=n;break;case 'O':g=o;break;
 case 'P':g=p;break;case 'R':g=r;break;case 'S':g=ss;break;case 'T':g=t;break;
 case 'U':g=u;break;default:return 0u;}
 return row<7u?g[row]:0u;
}
static nusantara_arm64_desktop_session_status_t teks(
 nusantara_arm64_desktop_session_v1_t *s,const nusantara_arm64_fdt_framebuffer_t *fb,
 const nusantara_arm64_framebuffer_window_mapping_t *m,shell_batch_t *b,
 nusantara_arm64_desktop_bridge_result_t *total,const char *str,
 uint32_t x,uint32_t y,uint32_t scale) {
 size_t i; unsigned row,col;
 for(i=0u;str[i]!='\0';i++)for(row=0u;row<7u;row++){
  uint8_t bits=glyph(str[i],row);
  for(col=0u;col<5u;col++)if(bits&(uint8_t)(1u<<(4u-col))){
   nusantara_arm64_desktop_session_status_t st=fill(s,fb,m,b,total,
    (int32_t)(x+(uint32_t)i*6u*scale+col*scale),
    (int32_t)(y+row*scale),scale,scale,245u,249u,255u);
   if(st!=NUSANTARA_ARM64_DESKTOP_SESSION_OK)return st;
  }
 }
 return NUSANTARA_ARM64_DESKTOP_SESSION_OK;
}
nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_shell_render_v1(
 nusantara_arm64_desktop_session_v1_t *s,const nusantara_arm64_fdt_framebuffer_t *fb,
 const nusantara_arm64_framebuffer_window_mapping_t *m,
 nusantara_arm64_desktop_bridge_result_t *result) {
 shell_batch_t b={{0},0u};
 nusantara_arm64_desktop_session_status_t st;
 uint32_t top,dock,tile_y,tile,scale;
 if(!result)return NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
 result->commands_processed=0u;result->pixels_written=0u;
 result->surface_status=NUSANTARA_ARM64_NATIVE_SURFACE_OK;
 if(!s||!fb||!m||fb->width<96u||fb->height<128u||fb->width>(uint32_t)INT32_MAX||fb->height>(uint32_t)INT32_MAX)
  return NUSANTARA_ARM64_DESKTOP_SESSION_INVALID_ARGUMENT;
 top=fb->height<36u?fb->height:36u; dock=fb->height<32u?fb->height:32u;
 tile=fb->height>=200u?48u:22u; tile_y=top+10u; scale=fb->width>=160u?2u:1u;
 st=fill(s,fb,m,&b,result,0,0,fb->width,fb->height,24u,38u,60u);if(st)return st;
 st=fill(s,fb,m,&b,result,0,0,fb->width,top,19u,31u,49u);if(st)return st;
 st=fill(s,fb,m,&b,result,0,(int32_t)(fb->height-dock),fb->width,dock,12u,20u,33u);if(st)return st;
 st=fill(s,fb,m,&b,result,20,(int32_t)tile_y,tile,tile,42u,112u,168u);if(st)return st;
 st=fill(s,fb,m,&b,result,25,(int32_t)(tile_y+5u),tile-10u,tile-10u,226u,239u,250u);if(st)return st;
 st=fill(s,fb,m,&b,result,29,(int32_t)(tile_y+9u),tile-18u,tile-18u,42u,112u,168u);if(st)return st;
 st=teks(s,fb,m,&b,result,"NUSANTARA OS",16u,10u,scale);if(st)return st;
 st=teks(s,fb,m,&b,result,"BERKAS",20u,tile_y+tile+5u,1u);if(st)return st;
 return kirim(s,fb,m,&b,result);
}
