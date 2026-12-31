/* SPDX-License-Identifier: Apache-2.0 */
#include "native-elf64-loader.h"
#define EH 64u
#define PH 56u
#define PT_LOAD 1u
#define PT_DYNAMIC 2u
#define PT_INTERP 3u
#define PF_X 1u
#define PF_W 2u
#define PF_R 4u
#define UMIN UINT64_C(0x1000)
#define ULIMIT UINT64_C(0x0000800000000000)
typedef struct { uint64_t start,end,offset,filesz,memsz; uint32_t flags; } segment;
static uint16_t r16(const uint8_t*p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t r32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t r64(const uint8_t*p){return (uint64_t)r32(p)|((uint64_t)r32(p+4)<<32);}
static int add_ok(uint64_t a,uint64_t b,uint64_t*out){if(b>UINT64_MAX-a)return 0;*out=a+b;return 1;}
static int power_of_two(uint64_t v){return v!=0u&&(v&(v-1u))==0u;}
nus_elf64_load_result nus_elf64_load_user_image(const void*image,size_t size,const nus_elf64_loader_ops*o,uint64_t*entry_out){
 const uint8_t*d=(const uint8_t*)image;segment s[NUS_ELF64_USER_MAX_SEGMENTS];
 uint16_t count,entsize;uint64_t phoff,entry,total=0;unsigned n=0;int entry_ok=0;
 if(!d||!o||!entry_out||!o->begin||!o->map||!o->copy||!o->zero||!o->commit||!o->abort)
  return NUS_ELF64_LOAD_INVALID_ARGUMENT;
 if(size<EH||size>NUS_ELF64_USER_MAX_IMAGE_BYTES)return NUS_ELF64_LOAD_RANGE;
 if(d[0]!=0x7f||d[1]!='E'||d[2]!='L'||d[3]!='F'||d[4]!=2||d[5]!=1||d[6]!=1||
    r16(d+16)!=2||r16(d+18)!=62||r32(d+20)!=1||r16(d+52)!=EH)
  return NUS_ELF64_LOAD_BAD_FORMAT;
 entry=r64(d+24);phoff=r64(d+32);entsize=r16(d+54);count=r16(d+56);
 if(entry<UMIN||entry>=ULIMIT||entsize!=PH||!count||count>NUS_ELF64_USER_MAX_SEGMENTS||
    phoff>size||(uint64_t)count*entsize>(uint64_t)size-phoff)
  return NUS_ELF64_LOAD_RANGE;
 for(uint16_t i=0;i<count;i++){
  const uint8_t*p=d+(size_t)phoff+(size_t)i*PH;
  uint32_t type=r32(p),flags=r32(p+4);
  uint64_t off=r64(p+8),va=r64(p+16),fs=r64(p+32),ms=r64(p+40),align=r64(p+48),end;
  if(type==PT_DYNAMIC||type==PT_INTERP)return NUS_ELF64_LOAD_UNSUPPORTED;
  if(type!=PT_LOAD)continue;
  if(n>=NUS_ELF64_USER_MAX_SEGMENTS||fs>ms||off>size||fs>(uint64_t)size-off||
     va<UMIN||!add_ok(va,ms,&end)||end>ULIMIT||(flags&PF_R)==0||
     (flags&~(PF_R|PF_W|PF_X))||((flags&PF_W)&&(flags&PF_X)))
   return NUS_ELF64_LOAD_RANGE;
  /* ELF requires p_align to be 0/1 or a power of two, and PT_LOAD file and
   * virtual addresses to be congruent modulo p_align. */
  if(align>1u&&(!power_of_two(align)||((va-off)&(align-1u))!=0u))
   return NUS_ELF64_LOAD_BAD_FORMAT;
  if(!ms)continue;
  if(ms>NUS_ELF64_USER_MAX_IMAGE_BYTES-total)return NUS_ELF64_LOAD_RANGE;
  total+=ms;
  for(unsigned j=0;j<n;j++)if(va<s[j].end&&s[j].start<end)return NUS_ELF64_LOAD_RANGE;
  s[n++]=(segment){va,end,off,fs,ms,flags};
  if((flags&PF_X)&&entry>=va&&entry<end)entry_ok=1;
 }
 if(!n||!entry_ok)return NUS_ELF64_LOAD_BAD_FORMAT;
 if(o->begin(o->context)!=0)return NUS_ELF64_LOAD_BACKEND;
 for(unsigned i=0;i<n;i++){
  segment*x=&s[i];
  if(o->map(o->context,x->start,x->memsz,(x->flags&PF_W)!=0,(x->flags&PF_X)!=0)!=0||
     (x->filesz&&o->copy(o->context,x->start,d+(size_t)x->offset,(size_t)x->filesz)!=0)||
     (x->memsz>x->filesz&&o->zero(o->context,x->start+x->filesz,(size_t)(x->memsz-x->filesz))!=0)){
   o->abort(o->context);return NUS_ELF64_LOAD_BACKEND;
  }
 }
 if(o->commit(o->context)!=0){o->abort(o->context);return NUS_ELF64_LOAD_BACKEND;}
 *entry_out=entry;return NUS_ELF64_LOAD_OK;
}
