/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-text-renderer-v1.h"
int main(void) {
 nusantara_arm64_desktop_draw_command_t commands[NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS];
 size_t count=0u,i;uint32_t total_width=0u;
 assert(nusantara_arm64_desktop_text_build_v1("NUSANTARA",10,20,1u,
  255u,255u,255u,255u,commands,NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS,&count)==NUSANTARA_ARM64_TEXT_OK);
 assert(count>0u&&count<=9u*21u);
 for(i=0u;i<count;i++) {
  assert(commands[i].kind==NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT);
  assert(commands[i].width>0u&&commands[i].height==1u);
  assert(commands[i].red==255u&&commands[i].alpha==255u);
 }
 assert(nusantara_arm64_desktop_text_build_v1("berkas",0,0,2u,1u,2u,3u,255u,
  commands,NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS,&count)==NUSANTARA_ARM64_TEXT_OK);
 assert(count>0u);
 assert(nusantara_arm64_desktop_text_build_v1("A",0,0,1u,0,0,0,255u,
  commands,0u,&count)==NUSANTARA_ARM64_TEXT_BUFFER_TOO_SMALL);
 assert(count==0u);
 assert(nusantara_arm64_desktop_text_build_v1("A",0,0,0u,0,0,0,255u,
  commands,NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS,&count)==NUSANTARA_ARM64_TEXT_INVALID_SCALE);
 assert(nusantara_arm64_desktop_text_build_v1("A",0,0,9u,0,0,0,255u,
  commands,NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS,&count)==NUSANTARA_ARM64_TEXT_INVALID_SCALE);
 assert(nusantara_arm64_desktop_text_build_v1("A",INT32_MAX-1,0,1u,0,0,0,255u,
  commands,NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS,&count)==NUSANTARA_ARM64_TEXT_COORDINATE_OVERFLOW);
 assert(nusantara_arm64_desktop_text_build_v1("A\xC3\x89",0,0,1u,0,0,0,255u,
  commands,NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS,&count)==NUSANTARA_ARM64_TEXT_INVALID_ARGUMENT);
 {
  char long_text[NUSANTARA_ARM64_DESKTOP_TEXT_MAX_CHARS+2u];
  for(i=0u;i<sizeof(long_text)-1u;i++)long_text[i]='A';
  long_text[sizeof(long_text)-1u]='\0';
  assert(nusantara_arm64_desktop_text_build_v1(long_text,0,0,1u,0,0,0,255u,
   commands,NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS,&count)==NUSANTARA_ARM64_TEXT_TOO_LONG);
 }
 total_width=0u;
 for(i=0u;i<count;i++)total_width+=commands[i].width;
 (void)total_width;
 return 0;
}
