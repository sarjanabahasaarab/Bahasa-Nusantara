/* SPDX-License-Identifier: Apache-2.0 */
#include "native-pic8259.h"
static int write_wait(const nus_x86_64_pic8259_ops *o,uint16_t p,uint8_t v) {
 if(o->write8(o->context,p,v)!=0)return -1;
 if(o->io_wait)o->io_wait(o->context);
 return 0;
}
int nus_x86_64_pic8259_init(nus_x86_64_pic8259 *p,const nus_x86_64_pic8259_ops *o) {
 uint8_t old_master,old_slave;
 if(!p||!o||!o->read8||!o->write8)return -1;
 if(o->read8(o->context,NUS_X86_64_PIC_MASTER_DATA,&old_master)!=0||
    o->read8(o->context,NUS_X86_64_PIC_SLAVE_DATA,&old_slave)!=0)return -2;
 /* Mask both controllers before changing vector offsets. */
 if(write_wait(o,NUS_X86_64_PIC_MASTER_DATA,0xffu)!=0||
    write_wait(o,NUS_X86_64_PIC_SLAVE_DATA,0xffu)!=0)return -3;
 if(write_wait(o,NUS_X86_64_PIC_MASTER_COMMAND,0x11u)!=0||
    write_wait(o,NUS_X86_64_PIC_SLAVE_COMMAND,0x11u)!=0||
    write_wait(o,NUS_X86_64_PIC_MASTER_DATA,NUS_X86_64_PIC_MASTER_VECTOR)!=0||
    write_wait(o,NUS_X86_64_PIC_SLAVE_DATA,NUS_X86_64_PIC_SLAVE_VECTOR)!=0||
    write_wait(o,NUS_X86_64_PIC_MASTER_DATA,0x04u)!=0||
    write_wait(o,NUS_X86_64_PIC_SLAVE_DATA,0x02u)!=0||
    write_wait(o,NUS_X86_64_PIC_MASTER_DATA,0x01u)!=0||
    write_wait(o,NUS_X86_64_PIC_SLAVE_DATA,0x01u)!=0) {
  /* Fail closed: keep both PICs masked if the sequence is interrupted. */
  (void)o->write8(o->context,NUS_X86_64_PIC_MASTER_DATA,0xffu);
  (void)o->write8(o->context,NUS_X86_64_PIC_SLAVE_DATA,0xffu);
  return -3;
 }
 p->ops=o;p->mask=0xffffu;p->master_vector=NUS_X86_64_PIC_MASTER_VECTOR;
 p->slave_vector=NUS_X86_64_PIC_SLAVE_VECTOR;p->initialized=1u;p->reserved=0u;
 (void)old_master;(void)old_slave;
 return 0;
}
int nus_x86_64_pic8259_set_mask(nus_x86_64_pic8259 *p,uint8_t irq,uint8_t masked) {
 uint16_t next;uint8_t master,slave;
 if(!p||p->initialized!=1u||p->reserved!=0u||irq>=NUS_X86_64_PIC_IRQ_COUNT||masked>1u)return -1;
 next=p->mask;
 if(masked)next=(uint16_t)(next|(uint16_t)(1u<<irq));
 else next=(uint16_t)(next&~(uint16_t)(1u<<irq));
 if((next&0xff00u)!=0xff00u)next=(uint16_t)(next&~(uint16_t)(1u<<2));
 else if(irq!=2u)next=(uint16_t)(next|(uint16_t)(1u<<2));
 master=(uint8_t)(next&0xffu);slave=(uint8_t)(next>>8);
 if(p->ops->write8(p->ops->context,NUS_X86_64_PIC_SLAVE_DATA,slave)!=0||
    p->ops->write8(p->ops->context,NUS_X86_64_PIC_MASTER_DATA,master)!=0)return -2;
 p->mask=next;return 0;
}
int nus_x86_64_pic8259_eoi(nus_x86_64_pic8259 *p,uint8_t irq) {
 if(!p||p->initialized!=1u||p->reserved!=0u||irq>=NUS_X86_64_PIC_IRQ_COUNT)return -1;
 if(irq>=8u&&p->ops->write8(p->ops->context,NUS_X86_64_PIC_SLAVE_COMMAND,0x20u)!=0)return -2;
 if(p->ops->write8(p->ops->context,NUS_X86_64_PIC_MASTER_COMMAND,0x20u)!=0)return -2;
 return 0;
}
