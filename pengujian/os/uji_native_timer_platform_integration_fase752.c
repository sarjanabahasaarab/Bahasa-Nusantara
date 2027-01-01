/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-legacy-timer-platform.h"
typedef struct fixture {
 uint16_t ports[128];uint8_t values[128];unsigned writes,waits,loads;
 uint64_t idt_base;uint16_t idt_limit;int interrupts_off;
} fixture;
static int read8(void *ctx,uint16_t port,uint8_t *value) {
 (void)ctx;(void)port;if(!value)return -1;*value=0xffu;return 0;
}
static int write8(void *ctx,uint16_t port,uint8_t value) {
 fixture *f=(fixture *)ctx;
 if(f->writes>=128u)return -1;
 f->ports[f->writes]=port;f->values[f->writes]=value;++f->writes;return 0;
}
static void io_wait(void *ctx){++((fixture *)ctx)->waits;}
static int disabled(void *ctx){return ((fixture *)ctx)->interrupts_off;}
static int load_idt(void *ctx,uint64_t base,uint16_t limit) {
 fixture *f=(fixture *)ctx;++f->loads;f->idt_base=base;f->idt_limit=limit;return 0;
}
void nus_x86_64_timer_irq0_stub(void) { }
int main(void) {
 fixture f; nus_x86_64_legacy_timer_platform platform;
 nus_x86_64_native_idt idt; nus_x86_64_reschedule_gate gate;
 nus_x86_64_idt_ops idt_ops; nus_x86_64_legacy_timer_io_ops io_ops;
 nus_x86_64_idt_gate before,after; nus_x86_64_timer_irq_frame frame;
 uint32_t pending=0u;unsigned i;int saw_unmask=0;
 memset(&f,0,sizeof(f));memset(&platform,0,sizeof(platform));memset(&idt,0,sizeof(idt));
 f.interrupts_off=1;idt_ops.context=&f;idt_ops.load_idt=load_idt;idt_ops.validate_kernel_range=0;
 io_ops.context=&f;io_ops.read8=read8;io_ops.write8=write8;io_ops.io_wait=io_wait;
 assert(nus_x86_64_reschedule_gate_init(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(nus_x86_64_native_idt_init(&idt,&idt_ops,UINT64_C(0xffff80000021a000))==0);
 assert(nus_x86_64_native_idt_set_gate(&idt,14u,UINT64_C(0xffff800000123450),
  NUS_X86_64_IDT_KERNEL_CODE_SELECTOR,1u,NUS_X86_64_IDT_INTERRUPT_GATE,0u)==0);
 assert(nus_x86_64_native_idt_get_gate(&idt,14u,&before)==0);
 assert(nus_x86_64_legacy_timer_platform_start_with_io(&platform,&idt,&gate,100u,
  disabled,&io_ops,UINT64_C(0xffff800000234560),&f)==0);
 assert(platform.initialized==1u&&idt.installed==1u&&f.loads==1u);
 assert(f.idt_base==UINT64_C(0xffff80000021a000)&&f.idt_limit==4095u);
 assert(platform.pit.requested_hz==100u&&platform.pit.divisor==11932u);
 assert(platform.pic.mask==0xfffeu);
 assert(nus_x86_64_native_idt_get_gate(&idt,14u,&after)==0);
 assert(memcmp(&before,&after,sizeof(before))==0);
 assert(nus_x86_64_native_idt_get_gate(&idt,32u,&after)==0);
 assert(after.selector==NUS_X86_64_IDT_KERNEL_CODE_SELECTOR&&after.ist==0u);
 assert(after.type_attributes==0x8eu);
 /* Last two PIC writes must unmask IRQ0 only after IDT and PIT are ready. */
 for(i=0u;i<f.writes;i++)if(f.ports[i]==NUS_X86_64_PIC_MASTER_DATA&&f.values[i]==0xfeu)saw_unmask=1;
 assert(saw_unmask&&f.ports[f.writes-1u]==NUS_X86_64_PIC_MASTER_DATA&&f.values[f.writes-1u]==0xfeu);
 assert(f.waits>0u);
 memset(&frame,0,sizeof(frame));frame.vector=NUS_X86_64_TIMER_IRQ_VECTOR;
 nus_x86_64_timer_irq_dispatch(&frame);
 assert(platform.timer_irq.ticks==1u&&platform.timer_irq.eoi_count==1u);
 assert(gate.pending==1u);
 assert(f.ports[f.writes-1u]==NUS_X86_64_PIC_MASTER_COMMAND&&f.values[f.writes-1u]==0x20u);
 assert(nus_x86_64_reschedule_gate_consume(&gate,&pending)==NUS_X86_64_RESCHEDULE_GATE_OK&&pending==1u);
 return 0;
}
