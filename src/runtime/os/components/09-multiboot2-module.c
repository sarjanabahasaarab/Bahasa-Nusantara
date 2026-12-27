#include "09-multiboot2-module.h"
#define MB2_TAG_END 0u
#define MB2_TAG_MODULE 3u
#define MB2_HEADER_BYTES 8u
#define MB2_MODULE_FIXED_BYTES 16u
static uint32_t read_le32(const uint8_t*p){
 return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static int ascii_name(const uint8_t*p,size_t n){
 if(n==0u||n>NUS_MB2_MODULE_NAME_MAX)return 0;
 for(size_t i=0u;i<n;++i)if(p[i]<0x21u||p[i]>0x7eu)return 0;
 return 1;
}
static int name_equal(const uint8_t*p,size_t n,const char*wanted,size_t wanted_n){
 if(n!=wanted_n)return 0;
 for(size_t i=0u;i<n;++i)if(p[i]!=(uint8_t)wanted[i])return 0;
 return 1;
}
static nus_mb2_module_result validate_module_tag(
 const uint8_t*tag,uint32_t size,uint32_t*start,uint32_t*end,
 const uint8_t**name,size_t*name_length){
 if(size<MB2_MODULE_FIXED_BYTES+2u)return NUS_MB2_MODULE_TAG;
 *start=read_le32(tag+8u);
 *end=read_le32(tag+12u);
 if(*start==0u||*start>=*end)return NUS_MB2_MODULE_RANGE;
 const uint8_t*text=tag+MB2_MODULE_FIXED_BYTES;
 size_t bytes=(size_t)size-MB2_MODULE_FIXED_BYTES;
 const uint8_t*nul=(const uint8_t*)0;
 for(size_t i=0u;i<bytes;++i){
  if(text[i]==0u){if(i!=bytes-1u)return NUS_MB2_MODULE_TAG;nul=text+i;break;}
 }
 if(nul==0)return NUS_MB2_MODULE_TAG;
 size_t length=(size_t)(nul-text);
 if(!ascii_name(text,length))return NUS_MB2_MODULE_TAG;
 *name=text;*name_length=length;
 return NUS_MB2_MODULE_OK;
}
nus_mb2_module_result nus_mb2_find_module(
 const void*multiboot_info,size_t available_bytes,const char*wanted_name,
 nus_mb2_module*out){
 const uint8_t*bytes=(const uint8_t*)multiboot_info;
 size_t wanted_length=0u,offset=MB2_HEADER_BYTES;
 uint32_t total,selected_start=0u,selected_end=0u;
 size_t selected_name_length=0u;
 const uint8_t*selected_name=0;
 unsigned selected_count=0u;
 int end_seen=0;
 nus_mb2_module candidate;
 if(!bytes||!wanted_name||!out)return NUS_MB2_MODULE_INVALID;
 while(wanted_name[wanted_length]!='\0'){
  if(wanted_length>=NUS_MB2_MODULE_NAME_MAX)return NUS_MB2_MODULE_INVALID;
  ++wanted_length;
 }
 if(wanted_length==0u)return NUS_MB2_MODULE_INVALID;
 if(available_bytes<16u)return NUS_MB2_MODULE_MBI;
 total=read_le32(bytes);
 if(read_le32(bytes+4u)!=0u||total<16u||total>available_bytes||(total&7u)!=0u)
  return NUS_MB2_MODULE_MBI;
 while(offset<(size_t)total){
  uint32_t type,size;
  if((size_t)total-offset<MB2_HEADER_BYTES)return NUS_MB2_MODULE_TAG;
  type=read_le32(bytes+offset);size=read_le32(bytes+offset+4u);
  if(size<MB2_HEADER_BYTES||(size_t)size>(size_t)total-offset)return NUS_MB2_MODULE_TAG;
  if(type==MB2_TAG_END){
   if(size!=MB2_HEADER_BYTES||offset+(size_t)size!=(size_t)total)return NUS_MB2_MODULE_TAG;
   end_seen=1;break;
  }
  if(type==MB2_TAG_MODULE){
   uint32_t start,end;const uint8_t*name;size_t name_length;
   nus_mb2_module_result result=validate_module_tag(bytes+offset,size,&start,&end,&name,&name_length);
   if(result!=NUS_MB2_MODULE_OK)return result;
   if(name_equal(name,name_length,wanted_name,wanted_length)){
    ++selected_count;selected_start=start;selected_end=end;
    selected_name=name;selected_name_length=name_length;
   }
  }
  if(size>UINT32_MAX-7u)return NUS_MB2_MODULE_TAG;
  size_t aligned=((size_t)size+7u)&~(size_t)7u;
  if(aligned>(size_t)total-offset)return NUS_MB2_MODULE_TAG;
  offset+=aligned;
 }
 if(!end_seen)return NUS_MB2_MODULE_TAG;
 if(selected_count==0u)return NUS_MB2_MODULE_MISSING;
 if(selected_count!=1u)return NUS_MB2_MODULE_DUPLICATE;

 /* A second bounded scan rejects aliases/overlap with any other module tag. */
 offset=MB2_HEADER_BYTES;
 while(offset<(size_t)total){
  uint32_t type=read_le32(bytes+offset),size=read_le32(bytes+offset+4u);
  if(type==MB2_TAG_END)break;
  if(type==MB2_TAG_MODULE){
   uint32_t start,end;const uint8_t*name;size_t name_length;
   nus_mb2_module_result result=validate_module_tag(bytes+offset,size,&start,&end,&name,&name_length);
   if(result!=NUS_MB2_MODULE_OK)return result;
   if(!(name_equal(name,name_length,wanted_name,wanted_length)&&
        start==selected_start&&end==selected_end)){
    if(start<selected_end&&selected_start<end)return NUS_MB2_MODULE_OVERLAP;
   }
  }
  offset+=((size_t)size+7u)&~(size_t)7u;
 }
 candidate.physical_start=selected_start;
 candidate.physical_end=selected_end;
 for(size_t i=0u;i<selected_name_length;++i)candidate.command_line[i]=(char)selected_name[i];
 candidate.command_line[selected_name_length]='\0';
 *out=candidate;
 return NUS_MB2_MODULE_OK;
}
