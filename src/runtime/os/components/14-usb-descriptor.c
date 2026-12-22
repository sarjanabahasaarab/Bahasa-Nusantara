#include "14-usb-descriptor.h"
int nus_usb_descriptor_read(const uint8_t *p,size_t n,nus_usb_descriptor *o){
 if(!p||!o)return 0;
 if(n<2u)return 0;
 if(p[0]<2u||p[0]>n)return 0;
 o->length=p[0];o->type=p[1];o->bytes=p;return 1;
}

int nus_usb_descriptor_chain_validate(const uint8_t *p,size_t n,size_t *count){
 size_t offset=0u;
 size_t descriptors=0u;
 if(!p||!count||n==0u)return 0;
 while(offset<n){
  size_t length;
  if(n-offset<2u)return 0;
  length=(size_t)p[offset];
  if(length<2u||length>n-offset)return 0;
  offset+=length;
  ++descriptors;
 }
 *count=descriptors;
 return 1;
}
