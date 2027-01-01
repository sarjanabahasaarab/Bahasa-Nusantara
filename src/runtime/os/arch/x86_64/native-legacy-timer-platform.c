/* SPDX-License-Identifier: Apache-2.0 */
#include "native-legacy-timer-platform.h"
#include "native-timer-idt.h"
#include "native-port-io.h"
extern void nus_x86_64_timer_irq0_stub(void);
static int pic_read(void *context,uint16_t port,uint8_t *value) {
 nus_x86_64_legacy_timer_platform *p=(nus_x86_64_legacy_timer_platform *)context;
 if(!p||!p->io_ops||!p->io_ops->read8)return -1;
 return p->io_ops->read8(p->io_ops->context,port,value);
}
static int port_write(void *context,uint16_t port,uint8_t value) {
 nus_x86_64_legacy_timer_platform *p=(nus_x86_64_legacy_timer_platform *)context;
 if(!p||!p->io_ops||!p->io_ops->write8)return -1;
 return p->io_ops->write8(p->io_ops->context,port,value);
}
static void pic_wait(void *context) {
 nus_x86_64_legacy_timer_platform *p=(nus_x86_64_legacy_timer_platform *)context;
 if(p&&p->io_ops&&p->io_ops->io_wait)p->io_ops->io_wait(p->io_ops->context);
}
static void timer_eoi(void *context) {
 nus_x86_64_legacy_timer_platform *p=(nus_x86_64_legacy_timer_platform *)context;
 if(!p||nus_x86_64_pic8259_eoi(&p->pic,0u)!=0)for(;;) { }
}
int nus_x86_64_legacy_timer_platform_start_with_io(
 nus_x86_64_legacy_timer_platform *p,
 nus_x86_64_native_idt *idt,
 nus_x86_64_reschedule_gate *gate,
 uint32_t frequency_hz,
 nus_x86_64_interrupts_disabled_fn interrupts_disabled,
 const nus_x86_64_legacy_timer_io_ops *io_ops,
 uint64_t timer_irq0_handler,
 void *context) {
 if(!p||!idt||!gate||!interrupts_disabled||!io_ops||!io_ops->read8||!io_ops->write8||!io_ops->io_wait||timer_irq0_handler==0u||frequency_hz==0u||
    p->initialized!=0u||p->reserved!=0u||idt->initialized!=1u||
    idt->installed!=0u||!idt->ops||!idt->ops->load_idt)return -1;
 if(interrupts_disabled(context)!=1)return -2;
 p->idt=idt;p->reschedule_gate=gate;p->context=context;p->io_ops=io_ops;
 p->interrupts_disabled=interrupts_disabled;
 p->pic_ops.context=p;p->pic_ops.read8=pic_read;p->pic_ops.write8=port_write;p->pic_ops.io_wait=pic_wait;
 p->pit_ops.context=p;p->pit_ops.write8=port_write;
 p->timer_ops.context=p;p->timer_ops.end_of_interrupt=timer_eoi;
 if(nus_x86_64_pic8259_init(&p->pic,&p->pic_ops)!=0)return -3;
 if(nus_x86_64_pit8254_init(&p->pit,&p->pit_ops)!=0||
    nus_x86_64_pit8254_set_frequency(&p->pit,frequency_hz)!=0)return -4;
 if(nus_x86_64_native_timer_idt_configure(idt,timer_irq0_handler)!=0||
    nus_x86_64_native_idt_install(idt)!=0)return -5;
 if(nus_x86_64_timer_irq_init(&p->timer_irq,&p->timer_ops,gate)!=0)return -6;
 /* IRQ0 is unmasked last: IDT, PIT, PIC, EOI bridge, and gate now exist. */
 if(nus_x86_64_pic8259_set_mask(&p->pic,0u,0u)!=0)return -7;
 p->initialized=1u;
 return 0;
}

static int native_read8(void *context,uint16_t port,uint8_t *value) {
 (void)context;if(!value)return -1;*value=nus_x86_64_inb(port);return 0;
}
static int native_write8(void *context,uint16_t port,uint8_t value) {
 (void)context;nus_x86_64_outb(port,value);return 0;
}
static void native_wait(void *context) {(void)context;nus_x86_64_io_wait();}
int nus_x86_64_legacy_timer_platform_start(
 nus_x86_64_legacy_timer_platform *p,nus_x86_64_native_idt *idt,
 nus_x86_64_reschedule_gate *gate,uint32_t frequency_hz,
 nus_x86_64_interrupts_disabled_fn interrupts_disabled,void *context) {
 static const nus_x86_64_legacy_timer_io_ops native_ops={
  0,native_read8,native_write8,native_wait
 };
 return nus_x86_64_legacy_timer_platform_start_with_io(
  p,idt,gate,frequency_hz,interrupts_disabled,&native_ops,
  (uint64_t)(uintptr_t)&nus_x86_64_timer_irq0_stub,context);
}
