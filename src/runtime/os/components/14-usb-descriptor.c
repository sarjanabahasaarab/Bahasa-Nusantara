#include "14-usb-descriptor.h"
int nus_usb_descriptor_read(const uint8_t *p,size_t n,nus_usb_descriptor *o){
 if(!p||!o)return 0;
 if(n<2u)return 0;
 if(p[0]<2u||p[0]>n)return 0;
 o->length=p[0];o->type=p[1];o->bytes=p;return 1;
}
