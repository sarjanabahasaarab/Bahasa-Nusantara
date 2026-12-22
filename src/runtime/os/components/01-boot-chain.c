#include "01-boot-chain.h"
static uint32_t le32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
nus_boot_status nus_boot_tag_at(const void *buffer,size_t length,size_t offset,nus_boot_tag *out){
 const uint8_t *p=(const uint8_t*)buffer; uint32_t size;
 if(!p||!out)return NUS_BOOT_INVALID;
 if(offset>length||length-offset<8u)return NUS_BOOT_TRUNCATED;
 size=le32(p+offset+4u);
 if(size<8u)return NUS_BOOT_MALFORMED;
 if((size_t)size>length-offset)return NUS_BOOT_TRUNCATED;
 out->type=le32(p+offset);out->size=size;out->payload=p+offset+8u;out->payload_size=(size_t)size-8u;
 return NUS_BOOT_OK;
}
