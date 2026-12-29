/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/elf64-load.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define IMAGE_SIZE 0x4000u
#define MAX_PAGES 8u
typedef struct {
 unsigned creates,destroys,allocs,releases,maps;
 int fail_create,fail_alloc_at,fail_map_at,fail_destroy;
 uint64_t phys[MAX_PAGES],va[MAX_PAGES];
 uint8_t writable[MAX_PAGES],executable[MAX_PAGES];
 _Alignas(4096) uint8_t pages[MAX_PAGES][4096];
 unsigned owned,mapped;
} fixture;
static uint8_t image[IMAGE_SIZE];
static void p16(size_t o,uint16_t v){image[o]=(uint8_t)v;image[o+1]=(uint8_t)(v>>8);}
static void p32(size_t o,uint32_t v){for(unsigned i=0;i<4;i++)image[o+i]=(uint8_t)(v>>(8u*i));}
static void p64(size_t o,uint64_t v){p32(o,(uint32_t)v);p32(o+4,(uint32_t)(v>>32));}
static size_t ph(unsigned i){return 64u+(size_t)i*56u;}
static void segment(unsigned i,uint32_t flags,uint64_t off,uint64_t va,uint64_t fs,uint64_t ms){
 size_t p=ph(i);p32(p,1);p32(p+4,flags);p64(p+8,off);p64(p+16,va);p64(p+24,va);
 p64(p+32,fs);p64(p+40,ms);p64(p+48,4096);
}
static void valid_image(void){
 memset(image,0,sizeof image);image[0]=0x7f;image[1]='E';image[2]='L';image[3]='F';
 image[4]=2;image[5]=1;image[6]=1;p16(16,2);p16(18,62);p32(20,1);
 p64(24,0x400000);p64(32,64);p16(52,64);p16(54,56);p16(56,2);
 segment(0,5,0x1000,0x400000,0x100,0x1000);
 segment(1,6,0x2000,0x402000,0x100,0x2000);
 for(unsigned i=0;i<0x100;i++){image[0x1000+i]=(uint8_t)(0x40u+i);image[0x2000+i]=(uint8_t)(0x80u+i);}
}
static int create(void *p,uint64_t id){fixture*f=p;(void)id;++f->creates;return f->fail_create?-1:0;}
static int destroy(void*p,uint64_t id){fixture*f=p;(void)id;++f->destroys;if(f->fail_destroy)return -1;f->releases+=f->mapped;f->mapped=0;f->owned=0;return 0;}
static int alloc(void*p,uint64_t*pa,uint8_t**alias){fixture*f=p;++f->allocs;if((int)f->allocs==f->fail_alloc_at||f->owned>=MAX_PAGES)return -1;unsigned n=f->owned++;*pa=0x300000u+(uint64_t)n*4096u;*alias=f->pages[n];memset(*alias,0xA5,4096);return 0;}
static int release(void*p,uint64_t pa){fixture*f=p;(void)pa;++f->releases;return 0;}
static int map(void*p,uint64_t id,uint64_t va,uint64_t pa,uint8_t w,uint8_t x){fixture*f=p;(void)id;++f->maps;if((int)f->maps==f->fail_map_at)return -1;unsigned n=f->maps-1;f->va[n]=va;f->phys[n]=pa;f->writable[n]=w;f->executable[n]=x;++f->mapped;return 0;}
static nus_x86_64_elf64_load_ops ops(fixture*f){nus_x86_64_elf64_load_ops o={f,create,destroy,alloc,release,map};return o;}
int main(void){
 fixture f={0};nus_x86_64_elf64_load_ops o=ops(&f);uint64_t entry=99;
 valid_image();assert(nus_x86_64_elf64_load(&o,1,image,sizeof image,&entry)==NUS_X86_64_ELF64_LOAD_OK);
 assert(entry==0x400000&&f.creates==1&&f.destroys==0&&f.maps==3&&f.owned==3);
 assert(f.va[0]==0x400000&&f.executable[0]&& !f.writable[0]);
 assert(f.va[1]==0x402000&&f.writable[1]&&!f.executable[1]);
 assert(f.va[2]==0x403000&&f.writable[2]&&!f.executable[2]);
 assert(f.pages[0][0]==image[0x1000]&&f.pages[1][0]==image[0x2000]);
 assert(f.pages[1][0x100]==0&&f.pages[2][0]==0); /* BSS */
 memset(&f,0,sizeof f);o=ops(&f);valid_image();f.fail_map_at=2;
 assert(nus_x86_64_elf64_load(&o,2,image,sizeof image,&entry)==NUS_X86_64_ELF64_LOAD_MAPPING_FAILURE);
 assert(f.destroys==1&&f.releases==2&&f.maps==2);
 memset(&f,0,sizeof f);o=ops(&f);valid_image();f.fail_alloc_at=2;
 assert(nus_x86_64_elf64_load(&o,3,image,sizeof image,&entry)==NUS_X86_64_ELF64_LOAD_FRAME_FAILURE);
 assert(f.destroys==1&&f.maps==1);
 memset(&f,0,sizeof f);o=ops(&f);valid_image();f.fail_create=1;
 assert(nus_x86_64_elf64_load(&o,4,image,sizeof image,&entry)==NUS_X86_64_ELF64_LOAD_ADDRESS_SPACE_FAILURE);
 assert(f.destroys==0);
 memset(&f,0,sizeof f);o=ops(&f);valid_image();f.fail_destroy=1;f.fail_map_at=1;
 assert(nus_x86_64_elf64_load(&o,5,image,sizeof image,&entry)==NUS_X86_64_ELF64_LOAD_ROLLBACK_FAILURE);
 valid_image();p64(ph(0)+16,0x400001);p64(ph(0)+48,1);
 memset(&f,0,sizeof f);o=ops(&f);
 assert(nus_x86_64_elf64_load(&o,6,image,sizeof image,&entry)==NUS_X86_64_ELF64_LOAD_UNSUPPORTED_LAYOUT);
 assert(f.creates==0);
 valid_image();p64(ph(0)+40,UINT64_C(0x10000000));p64(ph(1)+16,UINT64_C(0x10402000));
 memset(&f,0,sizeof f);o=ops(&f);
 assert(nus_x86_64_elf64_load(&o,7,image,sizeof image,&entry)==NUS_X86_64_ELF64_LOAD_IMAGE_TOO_LARGE);
 assert(f.creates==0&&f.allocs==0);
 puts("[LULUS] Phase 695 x86_64 ELF64 transactional loader, segment permissions, BSS zeroing and rollback.");
 return 0;
}
