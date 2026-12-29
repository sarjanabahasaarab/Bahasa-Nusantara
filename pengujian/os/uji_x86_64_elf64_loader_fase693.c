/* SPDX-License-Identifier: Apache-2.0 */
#include "elf64-loader.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define SZ 0x3000u
static uint8_t f[SZ];
static void p16(size_t o,uint16_t v){f[o]=(uint8_t)v;f[o+1]=(uint8_t)(v>>8);}
static void p32(size_t o,uint32_t v){for(unsigned i=0;i<4;i++)f[o+i]=(uint8_t)(v>>(8u*i));}
static void p64(size_t o,uint64_t v){p32(o,(uint32_t)v);p32(o+4,(uint32_t)(v>>32));}
static size_t ph(unsigned i){return 64u+(size_t)i*56u;}
static void seg(unsigned i,uint32_t type,uint32_t flags,uint64_t off,uint64_t va,uint64_t fs,uint64_t ms,uint64_t al){
 size_t p=ph(i);p32(p,type);p32(p+4,flags);p64(p+8,off);p64(p+16,va);p64(p+24,va);p64(p+32,fs);p64(p+40,ms);p64(p+48,al);
}
static void valid(void){
 memset(f,0,sizeof f);f[0]=0x7f;f[1]='E';f[2]='L';f[3]='F';f[4]=2;f[5]=1;f[6]=1;
 p16(16,2);p16(18,62);p32(20,1);p64(24,0x400100);p64(32,64);p16(52,64);p16(54,56);p16(56,2);
 seg(0,1,5,0x1000,0x400000,0x100,0x1000,0x1000);
 seg(1,1,6,0x2000,0x402000,0x80,0x1000,0x1000);
}
int main(void){
 nus_x86_64_elf64_image im;
 valid();assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_OK);
 assert(im.entry_point==0x400100&&im.segment_count==2&&im.total_memory_size==0x2000);
 f[4]=1;assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_UNSUPPORTED_FORMAT);
 valid();p16(18,183);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_UNSUPPORTED_FORMAT);
 valid();p64(ph(0)+32,UINT64_MAX);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_INVALID_SEGMENT);
 valid();p64(ph(0)+40,UINT64_MAX);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_INVALID_SEGMENT);
 valid();p32(ph(0)+4,7);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_INVALID_SEGMENT);
 valid();p64(ph(0)+48,3);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_INVALID_SEGMENT);
 valid();p64(ph(1)+16,0x400800);p64(ph(1)+48,1);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_OVERLAP);
 valid();p64(24,0x402100);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_ENTRY_NOT_EXECUTABLE);
 valid();p64(ph(0)+8,SZ-8);p64(ph(0)+32,0x100);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_INVALID_SEGMENT);
 valid();p32(ph(0),3);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_UNSUPPORTED_DYNAMIC);
 valid();p16(56,0xffff);assert(nus_x86_64_elf64_validate(f,sizeof f,&im)==NUS_X86_64_ELF64_TRUNCATED);
 assert(nus_x86_64_elf64_validate(f,32,&im)==NUS_X86_64_ELF64_TRUNCATED);
 assert(nus_x86_64_elf64_validate(NULL,sizeof f,&im)==NUS_X86_64_ELF64_INVALID_ARGUMENT);
 puts("[LULUS] Phase 693: x86_64 static ELF64 preflight, range, overlap, W^X, entry and malformed-image cases.");
 return 0;
}
