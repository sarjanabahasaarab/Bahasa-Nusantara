/* SPDX-License-Identifier: Apache-2.0 */
#include "elf64-loader.h"
#define EHDR 64u
#define PHDR 56u
#define ET_EXEC 2u
#define EM_X86_64 62u
#define PT_LOAD 1u
#define PT_DYNAMIC 2u
#define PT_INTERP 3u
#define PF_X 1u
#define PF_W 2u
#define PF_R 4u
static uint16_t u16(const uint8_t*p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t u32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t u64(const uint8_t*p){return (uint64_t)u32(p)|((uint64_t)u32(p+4)<<32);}
static int inside(uint64_t off,uint64_t size,size_t length){return off<=(uint64_t)length&&size<=(uint64_t)length-off;}
static int power2(uint64_t n){return n!=0u&&(n&(n-1u))==0u;}
/* Inputs are validated to lie below USER_MAX before this subtraction-based
 * overlap test, so endpoint addition cannot wrap. */
static int overlap(uint64_t a,uint64_t as,uint64_t b,uint64_t bs){return a < b+bs && b < a+as;}
nus_x86_64_elf64_status nus_x86_64_elf64_validate(const uint8_t *bytes,size_t length,nus_x86_64_elf64_image *image){
 uint64_t entry,phoff;uint16_t phentsize,phnum;int entry_x=0;
 if(!bytes||!image)return NUS_X86_64_ELF64_INVALID_ARGUMENT;
 image->entry_point=0;image->total_memory_size=0;image->segment_count=0;
 if(length<EHDR)return NUS_X86_64_ELF64_TRUNCATED;
 if(bytes[0]!=0x7f||bytes[1]!='E'||bytes[2]!='L'||bytes[3]!='F')return NUS_X86_64_ELF64_BAD_HEADER;
 if(bytes[4]!=2u||bytes[5]!=1u||bytes[6]!=1u)return NUS_X86_64_ELF64_UNSUPPORTED_FORMAT;
 if(u16(bytes+16)!=ET_EXEC||u16(bytes+18)!=EM_X86_64||u32(bytes+20)!=1u)return NUS_X86_64_ELF64_UNSUPPORTED_FORMAT;
 if(u16(bytes+52)!=EHDR)return NUS_X86_64_ELF64_BAD_HEADER;
 phentsize=u16(bytes+54);phnum=u16(bytes+56);phoff=u64(bytes+32);entry=u64(bytes+24);
 if(phentsize!=PHDR||phnum==0u)return NUS_X86_64_ELF64_BAD_HEADER;
 if(!inside(phoff,(uint64_t)phnum*phentsize,length))return NUS_X86_64_ELF64_TRUNCATED;
 for(size_t i=0;i<phnum;i++){
  const uint8_t *p=bytes+(size_t)phoff+i*phentsize;
  uint32_t type=u32(p),flags=u32(p+4);
  uint64_t off=u64(p+8),va=u64(p+16),filesz=u64(p+32),memsz=u64(p+40),align=u64(p+48),end;
  if(type==PT_DYNAMIC||type==PT_INTERP)return NUS_X86_64_ELF64_UNSUPPORTED_DYNAMIC;
  if(type!=PT_LOAD)continue;
  if(image->segment_count>=NUS_X86_64_ELF64_MAX_SEGMENTS)return NUS_X86_64_ELF64_TOO_MANY_SEGMENTS;
  if(memsz==0u||filesz>memsz||!inside(off,filesz,length)||(flags&~7u)!=0u||
     ((flags&PF_W)!=0u&&(flags&PF_X)!=0u))return NUS_X86_64_ELF64_INVALID_SEGMENT;
  if(va<NUS_X86_64_ELF64_USER_MIN||va>=NUS_X86_64_ELF64_USER_MAX||
     memsz>NUS_X86_64_ELF64_USER_MAX-va)return NUS_X86_64_ELF64_INVALID_SEGMENT;
  end=va+memsz;
  if(align>1u&&(!power2(align)||(va&(align-1u))!=(off&(align-1u))))return NUS_X86_64_ELF64_INVALID_SEGMENT;
  for(size_t j=0;j<image->segment_count;j++){
   const nus_x86_64_elf64_segment *prior=&image->segments[j];
   if(overlap(va,memsz,prior->virtual_address,prior->memory_size))return NUS_X86_64_ELF64_OVERLAP;
  }
  nus_x86_64_elf64_segment *s=&image->segments[image->segment_count++];
  s->file_offset=off;s->virtual_address=va;s->file_size=filesz;s->memory_size=memsz;s->alignment=align;s->flags=flags;
  if(memsz>UINT64_MAX-image->total_memory_size)return NUS_X86_64_ELF64_INVALID_SEGMENT;
  image->total_memory_size+=memsz;
  if((flags&PF_X)!=0u&&entry>=va&&entry<end)entry_x=1;
 }
 if(image->segment_count==0u)return NUS_X86_64_ELF64_INVALID_SEGMENT;
 if(!entry_x)return NUS_X86_64_ELF64_ENTRY_NOT_EXECUTABLE;
 image->entry_point=entry;return NUS_X86_64_ELF64_OK;
}
