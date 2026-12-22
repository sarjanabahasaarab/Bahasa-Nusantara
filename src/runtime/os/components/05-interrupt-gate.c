#include "05-interrupt-gate.h"
int nus_idt_gate_build(nus_idt_gate64 *g,uint64_t h,uint16_t selector,uint8_t ist,uint8_t privilege){
 if(!g||h==0u||selector==0u||ist>7u||privilege>3u)return 0;
 g->offset_low=(uint16_t)h;g->selector=selector;g->ist=ist;
 g->attributes=(uint8_t)(0x8Eu|(privilege<<5));
 g->offset_mid=(uint16_t)(h>>16);g->offset_high=(uint32_t)(h>>32);g->reserved=0u;
 return 1;
}
