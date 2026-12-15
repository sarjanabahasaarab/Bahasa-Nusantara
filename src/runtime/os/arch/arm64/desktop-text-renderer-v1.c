/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-text-renderer-v1.h"
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

/* Five-bit rows, top to bottom. Lowercase is intentionally rendered uppercase. */
static const uint8_t font[41][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
 {14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
 {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
 {14,4,4,4,4,4,14},{7,2,2,2,18,18,12},
 {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},
 {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},
 {17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},
 {14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
 {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
 {0,0,0,31,0,0,0},{0,0,0,0,0,12,12},
 {0,4,4,0,4,4,0},{1,2,4,8,16,0,0},
 {14,17,1,2,4,0,4}
};
static int glyph_index(unsigned char ch) {
 if(ch>='a'&&ch<='z')ch=(unsigned char)(ch-'a'+'A');
 if(ch>='A'&&ch<='Z')return (int)(ch-'A');
 if(ch>='0'&&ch<='9')return 26+(int)(ch-'0');
 switch(ch) {
  case '-':return 36; case '.':return 37; case ':':return 38;
  case '/':return 39; case '?':return 40; default:return -1;
 }
}
nusantara_arm64_text_status_t
nusantara_arm64_desktop_text_build_v1(
 const char *text,int32_t x,int32_t y,uint32_t scale,
 uint8_t red,uint8_t green,uint8_t blue,uint8_t alpha,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,
 size_t *out_count) {
 size_t length=0u,count=0u,i;
 if(out_count==0||text==0||(capacity!=0u&&commands==0))
  return NUSANTARA_ARM64_TEXT_INVALID_ARGUMENT;
 *out_count=0u;
 if(scale==0u||scale>8u)return NUSANTARA_ARM64_TEXT_INVALID_SCALE;
 while(text[length]!='\0') {
  if(length>=NUSANTARA_ARM64_DESKTOP_TEXT_MAX_CHARS)
   return NUSANTARA_ARM64_TEXT_TOO_LONG;
  ++length;
 }
 /* At most three horizontal runs per glyph row, seven rows per glyph. */
 if(length>NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS/21u)
  return NUSANTARA_ARM64_TEXT_TOO_LONG;
 if(capacity<length*21u)return NUSANTARA_ARM64_TEXT_BUFFER_TOO_SMALL;
 for(i=0u;i<length;i++) {
  unsigned char ch=(unsigned char)text[i];
  int index;
  uint32_t row;
  int64_t origin_x=(int64_t)x+(int64_t)i*6*(int64_t)scale;
  if(ch==' ')continue;
  if(ch<0x20u||ch>0x7eu)return NUSANTARA_ARM64_TEXT_INVALID_ARGUMENT;
  index=glyph_index(ch);
  if(index<0)index=40;
  if(origin_x<INT32_MIN||origin_x>INT32_MAX||
     origin_x+5*(int64_t)scale>INT32_MAX||
     (int64_t)y+7*(int64_t)scale>INT32_MAX)
   return NUSANTARA_ARM64_TEXT_COORDINATE_OVERFLOW;
  for(row=0u;row<7u;row++) {
   uint32_t col=0u;
   while(col<5u) {
    uint32_t start;
    while(col<5u&&((font[index][row]>>(4u-col))&1u)==0u)++col;
    if(col==5u)break;
    start=col;
    while(col<5u&&((font[index][row]>>(4u-col))&1u)!=0u)++col;
    commands[count++]=(nusantara_arm64_desktop_draw_command_t){
     NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT,
     (int32_t)(origin_x+(int64_t)start*scale),
     (int32_t)((int64_t)y+(int64_t)row*scale),
     (col-start)*scale,scale,red,green,blue,alpha};
   }
  }
 }
 *out_count=count;
 return NUSANTARA_ARM64_TEXT_OK;
}
