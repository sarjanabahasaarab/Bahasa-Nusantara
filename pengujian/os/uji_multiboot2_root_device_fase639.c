#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-multiboot2-root-device.h"
static void put32(uint8_t*p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
static size_t add_tag(uint8_t*b,size_t at,uint32_t type,const char*text,size_t text_bytes){
 size_t size=8u+text_bytes,aligned=(size+7u)&~(size_t)7u;
 put32(b+at,type);put32(b+at+4u,(uint32_t)size);
 if(text_bytes)memcpy(b+at+8u,text,text_bytes);
 memset(b+at+size,0,aligned-size);return at+aligned;
}
static size_t finish(uint8_t*b,size_t at){
 put32(b+at,0u);put32(b+at+4u,8u);at+=8u;
 put32(b,(uint32_t)at);put32(b+4u,0u);return at;
}
int main(void){
 const char uuid[]="12345678-9abc-4def-8123-456789abcdef";
 const char valid[]="console=ttyS0 root=PARTUUID=12345678-9abc-4def-8123-456789abcdef quiet";
 uint8_t mbi[512];nus_mb2_root_device out;
 memset(mbi,0,sizeof mbi);size_t n=add_tag(mbi,8u,1u,valid,sizeof valid);n=finish(mbi,n);
 memset(&out,0xA5,sizeof out);
 assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_OK);
 assert(out.kind==NUS_MB2_ROOT_PARTUUID&&strcmp(out.partuuid,uuid)==0);

 /* A valid MBI without a command-line root keeps the root selection unset. */
 memset(mbi,0,sizeof mbi);n=finish(mbi,8u);memset(&out,0xA5,sizeof out);
 assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_OK);
 assert(out.kind==NUS_MB2_ROOT_NONE&&out.partuuid[0]=='\0');

 /* Unsupported root selector and malformed UUID are rejected atomically. */
 {
  const char bad[]="root=UUID=12345678-9abc-4def-8123-456789abcdef";
  memset(mbi,0,sizeof mbi);n=add_tag(mbi,8u,1u,bad,sizeof bad);n=finish(mbi,n);
  memset(&out,0xA5,sizeof out);nus_mb2_root_device before=out;
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_UNSUPPORTED);
  assert(memcmp(&out,&before,sizeof out)==0);
 }
 {
  const char bad[]="root=PARTUUID=12345678-9abc-4def-8123-456789abcdeg";
  memset(mbi,0,sizeof mbi);n=add_tag(mbi,8u,1u,bad,sizeof bad);n=finish(mbi,n);
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_UNSUPPORTED);
 }
 /* Duplicate root parameters and duplicate command-line tags fail closed. */
 {
  const char dup[]="root=PARTUUID=12345678-9abc-4def-8123-456789abcdef root=PARTUUID=12345678-9abc-4def-8123-456789abcdef";
  memset(mbi,0,sizeof mbi);n=add_tag(mbi,8u,1u,dup,sizeof dup);n=finish(mbi,n);
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_DUPLICATE);
 }
 {
  memset(mbi,0,sizeof mbi);n=add_tag(mbi,8u,1u,"quiet",6u);
  n=add_tag(mbi,n,1u,valid,sizeof valid);n=finish(mbi,n);
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_DUPLICATE);
 }
 /* Unterminated and non-zero padded command lines are rejected. */
 {
  const char no_nul[]="root=PARTUUID=12345678-9abc-4def-8123-456789abcdef";
  memset(mbi,0,sizeof mbi);n=add_tag(mbi,8u,1u,no_nul,sizeof no_nul-1u);n=finish(mbi,n);
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_CMDLINE);
 }
 {
  const char text[]={'q','u','i','e','t','\0','X'};
  memset(mbi,0,sizeof mbi);n=add_tag(mbi,8u,1u,text,sizeof text);n=finish(mbi,n);
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_CMDLINE);
 }
 /* Header, tag length, total-size and end-tag boundaries are checked. */
 {
  memset(mbi,0,sizeof mbi);n=finish(mbi,8u);put32(mbi,7u);
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_MBI);
  put32(mbi,(uint32_t)n);put32(mbi+4u,1u);
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_MBI);
  put32(mbi+4u,0u);put32(mbi+12u,9u);
  assert(nus_mb2_parse_root_device(mbi,n,&out)==NUS_MB2_ROOT_TAG);
  put32(mbi+12u,8u);
  assert(nus_mb2_parse_root_device(mbi,n-1u,&out)==NUS_MB2_ROOT_INVALID);
 }
 return 0;
}
