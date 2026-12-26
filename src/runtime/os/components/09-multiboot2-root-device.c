#include "09-multiboot2-root-device.h"
#define MB2_TAG_END 0u
#define MB2_TAG_CMDLINE 1u
#define MB2_HEADER_BYTES 8u
#define MB2_ROOT_PREFIX "root=PARTUUID="
static uint32_t read_le32(const uint8_t*p){
 return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static int bytes_equal(const uint8_t*a,const char*b,size_t n){for(size_t i=0;i<n;++i)if(a[i]!=(uint8_t)b[i])return 0;return 1;}
static int uuid_valid(const char*p,size_t n){
 if(n!=NUS_MB2_ROOT_PARTUUID_LENGTH)return 0;
 for(size_t i=0;i<n;++i){
  if(i==8u||i==13u||i==18u||i==23u){if(p[i]!='-')return 0;}
  else if(!((p[i]>='0'&&p[i]<='9')||(p[i]>='a'&&p[i]<='f')||
            (p[i]>='A'&&p[i]<='F')))return 0;
 }
 return 1;
}
static nus_mb2_root_result parse_command_line(const uint8_t*text,size_t bytes,
 nus_mb2_root_device*candidate){
 size_t end=0u;int found=0;
 while(end<bytes&&text[end]!=0u){
  if(text[end]<0x20u||text[end]>0x7eu)return NUS_MB2_ROOT_CMDLINE;
  ++end;
 }
 if(end==bytes)return NUS_MB2_ROOT_CMDLINE;
 for(size_t i=end+1u;i<bytes;++i)if(text[i]!=0u)return NUS_MB2_ROOT_CMDLINE;
 size_t cursor=0u;
 while(cursor<end){
  while(cursor<end&&text[cursor]==' ')++cursor;
  if(cursor==end)break;
  size_t token_start=cursor;
  while(cursor<end&&text[cursor]!=' ')++cursor;
  size_t token_length=cursor-token_start;
  static const char prefix[]=MB2_ROOT_PREFIX;
  if(token_length>=5u&&bytes_equal(text+token_start,"root=",5u)){
   if(found)return NUS_MB2_ROOT_DUPLICATE;
   found=1;
   if(token_length!=sizeof(prefix)-1u+NUS_MB2_ROOT_PARTUUID_LENGTH||
      !bytes_equal(text+token_start,prefix,sizeof(prefix)-1u)||
      !uuid_valid((const char*)text+token_start+sizeof(prefix)-1u,
                  NUS_MB2_ROOT_PARTUUID_LENGTH))
    return NUS_MB2_ROOT_UNSUPPORTED;
   candidate->kind=NUS_MB2_ROOT_PARTUUID;
   for(size_t i=0;i<NUS_MB2_ROOT_PARTUUID_LENGTH;++i)
    candidate->partuuid[i]=(char)text[token_start+sizeof(prefix)-1u+i];
   candidate->partuuid[NUS_MB2_ROOT_PARTUUID_LENGTH]='\0';
  }
 }
 return NUS_MB2_ROOT_OK;
}
nus_mb2_root_result nus_mb2_parse_root_device(
 const void*multiboot_info,size_t available_bytes,nus_mb2_root_device*out){
 const uint8_t*bytes=(const uint8_t*)multiboot_info;
 nus_mb2_root_device candidate;
 uint32_t total;size_t offset=MB2_HEADER_BYTES;int command_line_seen=0,end_seen=0;
 if(!bytes||!out||available_bytes<16u)return NUS_MB2_ROOT_INVALID;
 total=read_le32(bytes);
 if(read_le32(bytes+4u)!=0u||total<16u||total>available_bytes||(total&7u)!=0u)
  return NUS_MB2_ROOT_MBI;
 candidate.kind=NUS_MB2_ROOT_NONE;
 for(size_t i=0;i<sizeof candidate.partuuid;++i)candidate.partuuid[i]='\0';
 while(offset<total){
  uint32_t type,size;
  if(total-offset<MB2_HEADER_BYTES)return NUS_MB2_ROOT_TAG;
  type=read_le32(bytes+offset);size=read_le32(bytes+offset+4u);
  if(size<MB2_HEADER_BYTES||size>total-offset)return NUS_MB2_ROOT_TAG;
  if(type==MB2_TAG_END){
   if(size!=MB2_HEADER_BYTES||offset+size!=total)return NUS_MB2_ROOT_TAG;
   end_seen=1;break;
  }
  if(type==MB2_TAG_CMDLINE){
   if(command_line_seen)return NUS_MB2_ROOT_DUPLICATE;
   command_line_seen=1;
   nus_mb2_root_result parsed=parse_command_line(bytes+offset+MB2_HEADER_BYTES,
                                                  size-MB2_HEADER_BYTES,&candidate);
   if(parsed!=NUS_MB2_ROOT_OK)return parsed;
  }
  if(size>UINT32_MAX-7u)return NUS_MB2_ROOT_TAG;
  size_t aligned=((size_t)size+7u)&~(size_t)7u;
  if(aligned>total-offset)return NUS_MB2_ROOT_TAG;
  offset+=aligned;
 }
 if(!end_seen)return NUS_MB2_ROOT_TAG;
 *out=candidate;
 return NUS_MB2_ROOT_OK;
}
