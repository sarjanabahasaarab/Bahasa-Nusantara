/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-pic8259.h"
typedef struct fixture {uint8_t ports[65536];uint16_t writes[128];uint8_t values[128];unsigned count,waits;} fixture;
static int rd(void *c,uint16_t port,uint8_t *v){fixture*f=c;*v=f->ports[port];return 0;}
static int wr(void *c,uint16_t port,uint8_t v){fixture*f=c;if(f->count<128u){f->writes[f->count]=port;f->values[f->count]=v;}++f->count;f->ports[port]=v;return 0;}
static void wait_io(void*c){((fixture*)c)->waits++;}
int main(void){
 fixture f;memset(&f,0,sizeof(f));
 nus_x86_64_pic8259_ops ops={&f,rd,wr,wait_io};
 nus_x86_64_pic8259 pic;
 assert(nus_x86_64_pic8259_init(&pic,&ops)==0);
 assert(pic.initialized==1u&&pic.mask==0xffffu);
 assert(f.writes[0]==NUS_X86_64_PIC_MASTER_DATA&&f.values[0]==0xffu);
 assert(f.writes[1]==NUS_X86_64_PIC_SLAVE_DATA&&f.values[1]==0xffu);
 assert(f.ports[NUS_X86_64_PIC_MASTER_COMMAND]==0x11u);
 assert(f.ports[NUS_X86_64_PIC_SLAVE_COMMAND]==0x11u);
 assert(f.waits==10u);
 assert(nus_x86_64_pic8259_set_mask(&pic,0u,0u)==0);
 assert((pic.mask&1u)==0u);
 assert(nus_x86_64_pic8259_set_mask(&pic,10u,0u)==0);
 assert((pic.mask&(1u<<10))==0u&&(pic.mask&(1u<<2))==0u);
 assert(nus_x86_64_pic8259_set_mask(&pic,10u,1u)==0);
 assert((pic.mask&(1u<<2))!=0u);
 assert(nus_x86_64_pic8259_eoi(&pic,0u)==0);
 assert(f.writes[f.count-1u]==NUS_X86_64_PIC_MASTER_COMMAND);
 assert(nus_x86_64_pic8259_eoi(&pic,10u)==0);
 assert(f.writes[f.count-2u]==NUS_X86_64_PIC_SLAVE_COMMAND);
 assert(f.writes[f.count-1u]==NUS_X86_64_PIC_MASTER_COMMAND);
 assert(nus_x86_64_pic8259_set_mask(&pic,16u,0u)!=0);
 assert(nus_x86_64_pic8259_eoi(&pic,16u)!=0);
 return 0;
}
