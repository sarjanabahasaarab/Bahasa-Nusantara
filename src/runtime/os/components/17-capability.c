#include "17-capability.h"
int nus_capability_authorizes(const nus_capability *c,uint64_t s,uint64_t o,uint32_t r,uint32_t g){
 if(!c||s==0u||o==0u||r==0u||g==0u)return 0;
 if(c->subject!=s||c->object!=o||c->generation!=g)return 0;
 return (c->rights&r)==r;
}
