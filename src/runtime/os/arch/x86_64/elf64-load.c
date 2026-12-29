/* SPDX-License-Identifier: Apache-2.0 */
#include "elf64-load.h"
#include <string.h>
#define PAGE_MASK (NUS_X86_64_ELF64_LOAD_PAGE_SIZE-1u)
#define PF_X 1u
#define PF_W 2u
static int valid_ops(const nus_x86_64_elf64_load_ops *o) {
 return o && o->create_space && o->destroy_space && o->allocate_page &&
        o->release_page && o->map_user_page;
}
static int valid_frame(uint64_t p,const uint8_t *a) {
 return a && (((uintptr_t)a & PAGE_MASK)==0u) &&
        ((p & PAGE_MASK)==0u) && p!=0u &&
        (p & ~UINT64_C(0x000FFFFFFFFFF000))==0u;
}
static nus_x86_64_elf64_load_status rollback(
 const nus_x86_64_elf64_load_ops *o,uint64_t id,
 nus_x86_64_elf64_load_status cause) {
 return o->destroy_space(o->context,id)==0 ? cause :
        NUS_X86_64_ELF64_LOAD_ROLLBACK_FAILURE;
}
nus_x86_64_elf64_load_status nus_x86_64_elf64_load(
 const nus_x86_64_elf64_load_ops *o,uint64_t id,
 const uint8_t *bytes,size_t length,uint64_t *entry) {
 nus_x86_64_elf64_image image;
 nus_x86_64_elf64_status validation;
 uint64_t total_pages=0u;
 if(!valid_ops(o)||id==0u||!bytes||!entry)
  return NUS_X86_64_ELF64_LOAD_INVALID_ARGUMENT;
 *entry=0u;
 validation=nus_x86_64_elf64_validate(bytes,length,&image);
 if(validation!=NUS_X86_64_ELF64_OK)
  return NUS_X86_64_ELF64_LOAD_INVALID_IMAGE;
 /* Keep one segment as the sole owner of each mapped page. This avoids
  * ambiguous shared-page permissions and makes rollback deterministic. */
 for(size_t i=0;i<image.segment_count;i++) {
  const nus_x86_64_elf64_segment *s=&image.segments[i];
  uint64_t rounded;
  if((s->virtual_address & PAGE_MASK)!=0u ||
     s->memory_size>UINT64_MAX-PAGE_MASK)
   return NUS_X86_64_ELF64_LOAD_UNSUPPORTED_LAYOUT;
  rounded=(s->memory_size+PAGE_MASK)&~PAGE_MASK;
  if(rounded/NUS_X86_64_ELF64_LOAD_PAGE_SIZE >
     NUS_X86_64_ELF64_LOAD_MAX_PAGES-total_pages)
   return NUS_X86_64_ELF64_LOAD_IMAGE_TOO_LARGE;
  total_pages+=rounded/NUS_X86_64_ELF64_LOAD_PAGE_SIZE;
  if(rounded>NUS_X86_64_ELF64_USER_MAX-s->virtual_address)
   return NUS_X86_64_ELF64_LOAD_UNSUPPORTED_LAYOUT;
  for(size_t j=0;j<i;j++) {
   const nus_x86_64_elf64_segment *p=&image.segments[j];
   uint64_t pr=(p->memory_size+PAGE_MASK)&~PAGE_MASK;
   if(s->virtual_address<p->virtual_address+pr &&
      p->virtual_address<s->virtual_address+rounded)
    return NUS_X86_64_ELF64_LOAD_UNSUPPORTED_LAYOUT;
  }
 }
 if(o->create_space(o->context,id)!=0)
  return NUS_X86_64_ELF64_LOAD_ADDRESS_SPACE_FAILURE;
 for(size_t i=0;i<image.segment_count;i++) {
  const nus_x86_64_elf64_segment *s=&image.segments[i];
  uint64_t pages=(s->memory_size+PAGE_MASK)/NUS_X86_64_ELF64_LOAD_PAGE_SIZE;
  for(uint64_t n=0;n<pages;n++) {
   uint64_t physical=0u;
   uint8_t *alias=0;
   uint64_t copied=n*NUS_X86_64_ELF64_LOAD_PAGE_SIZE;
   uint64_t remaining=s->file_size>copied?s->file_size-copied:0u;
   size_t amount=(size_t)(remaining>NUS_X86_64_ELF64_LOAD_PAGE_SIZE?
                          NUS_X86_64_ELF64_LOAD_PAGE_SIZE:remaining);
   if(o->allocate_page(o->context,&physical,&alias)!=0)
    return rollback(o,id,NUS_X86_64_ELF64_LOAD_FRAME_FAILURE);
   if(!valid_frame(physical,alias)) {
    if(physical!=0u && (physical&PAGE_MASK)==0u &&
       (physical&~UINT64_C(0x000FFFFFFFFFF000))==0u &&
       o->release_page(o->context,physical)!=0)
     return rollback(o,id,NUS_X86_64_ELF64_LOAD_ROLLBACK_FAILURE);
    return rollback(o,id,NUS_X86_64_ELF64_LOAD_FRAME_FAILURE);
   }
   memset(alias,0,(size_t)NUS_X86_64_ELF64_LOAD_PAGE_SIZE);
   if(amount!=0u)
    memcpy(alias,bytes+(size_t)(s->file_offset+copied),amount);
   if(o->map_user_page(o->context,id,
       s->virtual_address+n*NUS_X86_64_ELF64_LOAD_PAGE_SIZE,
       physical,(uint8_t)((s->flags&PF_W)!=0u),
       (uint8_t)((s->flags&PF_X)!=0u))!=0) {
    if(o->release_page(o->context,physical)!=0)
     return rollback(o,id,NUS_X86_64_ELF64_LOAD_ROLLBACK_FAILURE);
    return rollback(o,id,NUS_X86_64_ELF64_LOAD_MAPPING_FAILURE);
   }
  }
 }
 *entry=image.entry_point;
 return NUS_X86_64_ELF64_LOAD_OK;
}
