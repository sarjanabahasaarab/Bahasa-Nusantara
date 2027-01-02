/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-exception-platform.h"

typedef struct fixture {
    unsigned order, gdt_order, tr_order, idt_order, resolve_calls, fatal_calls;
    uint64_t idt_base;
    uint16_t idt_limit;
    nus_x86_64_exception_dispatcher dispatcher;
} fixture;
static int load_gdt(void *p,uint64_t b,uint16_t l){fixture*f=p;(void)b;(void)l;f->gdt_order=++f->order;return 0;}
static int load_tr(void *p,uint16_t s){fixture*f=p;assert(s==NUS_X86_64_TSS_SELECTOR);f->tr_order=++f->order;return 0;}
static int load_idt(void *p,uint64_t b,uint16_t l){fixture*f=p;f->idt_order=++f->order;f->idt_base=b;f->idt_limit=l;return 0;}
static nus_x86_64_exception_dispatcher *resolve(void *p){fixture*f=p;f->resolve_calls++;return &f->dispatcher;}
static void fatal(void *p,const nus_x86_64_exception_frame *fr,nus_x86_64_exception_disposition d){fixture*f=p;(void)fr;(void)d;f->fatal_calls++;}
static int handle_user(void *p,const nus_x86_64_exception_frame *fr,uint64_t cr2){(void)p;(void)fr;(void)cr2;return 1;}
static void handle_kernel(void *p,const nus_x86_64_exception_frame *fr,uint64_t cr2){(void)p;(void)fr;(void)cr2;}
static uint64_t read_cr2(void *p){(void)p;return 0u;}
int main(void){
 fixture f={0},bad={0};
 nus_x86_64_exception_dispatch_ops dispatch_ops={0};
 nus_x86_64_gdt_tss_ops go={&f,load_gdt,load_tr};
 nus_x86_64_idt_ops io={&f,load_idt,0};
 nus_x86_64_gdt_tss_ops bad_go={&bad,load_gdt,load_tr};
 nus_x86_64_idt_ops bad_io={&bad,load_idt,0};
 nus_x86_64_native_gdt_tss gt,bad_gt;
 nus_x86_64_native_idt idt,bad_idt;
 nus_x86_64_exception_bridge_ops bo={&f,resolve,fatal};
 nus_x86_64_exception_bridge_ops bad_bo={&bad,resolve,fatal};
 uint64_t handlers[32];uint8_t ist[32]={0};
 nus_x86_64_exception_platform_config c,bad_c;
 unsigned i;
 memset(&gt,0,sizeof(gt));memset(&idt,0,sizeof(idt));memset(&c,0,sizeof(c));
 memset(&bad_gt,0,sizeof(bad_gt));memset(&bad_idt,0,sizeof(bad_idt));memset(&bad_c,0,sizeof(bad_c));

 /* An uninitialized BSP dispatcher must be rejected before any table mutation. */
 assert(nus_x86_64_native_gdt_tss_init(&bad_gt,&bad_go,UINT64_C(0xffff800000001000),UINT64_C(0xffff800000002000))==0);
 assert(nus_x86_64_native_idt_init(&bad_idt,&bad_io,UINT64_C(0xffff800000003000))==0);
 for(i=0;i<32;i++)handlers[i]=UINT64_C(0xffff800000100000)+(uint64_t)i*16u;
 bad_c.gdt_tss=&bad_gt;bad_c.idt=&bad_idt;bad_c.bridge_ops=&bad_bo;
 bad_c.handler_addresses=handlers;bad_c.ist_by_vector=ist;
 bad_c.rsp0_top=UINT64_C(0xffff800000010000);
 assert(nus_x86_64_exception_platform_activate(&bad_c)==-2);
 assert(bad.resolve_calls==1u);
 assert(bad.order==0u&&bad_gt.installed==0u&&bad_idt.installed==0u);
 assert(bad_gt.tss.rsp0==0u);

 /* Successful BSP setup requires a fully initialized dispatcher. */
 dispatch_ops.handle_user_exception=handle_user;
 dispatch_ops.handle_kernel_exception=handle_kernel;
 dispatch_ops.read_cr2=read_cr2;
 assert(nus_x86_64_exception_dispatcher_init(&f.dispatcher,&dispatch_ops)==0);
 assert(nus_x86_64_native_gdt_tss_init(&gt,&go,UINT64_C(0xffff800000001000),UINT64_C(0xffff800000002000))==0);
 assert(nus_x86_64_native_idt_init(&idt,&io,UINT64_C(0xffff800000003000))==0);
 ist[2]=2u;ist[8]=1u;ist[18]=3u;
 c.gdt_tss=&gt;c.idt=&idt;c.bridge_ops=&bo;c.handler_addresses=handlers;c.ist_by_vector=ist;
 c.rsp0_top=UINT64_C(0xffff800000010000);
 c.ist_top[0]=UINT64_C(0xffff800000020000);
 c.ist_top[1]=UINT64_C(0xffff800000030000);
 c.ist_top[2]=UINT64_C(0xffff800000040000);
 assert(nus_x86_64_exception_platform_activate(&c)==0);
 assert(gt.installed==1u&&idt.installed==1u);
 assert(gt.tss.rsp0==c.rsp0_top&&gt.tss.ist1==c.ist_top[0]&&gt.tss.ist2==c.ist_top[1]&&gt.tss.ist3==c.ist_top[2]);
 assert(f.gdt_order<f.tr_order&&f.tr_order<f.idt_order);
 assert(f.idt_base==idt.table_address&&f.idt_limit==NUS_X86_64_IDT_BYTES-1u);
 assert(f.resolve_calls>=2u);
 assert(nus_x86_64_exception_platform_activate(&c)!=0);
 return 0;
}
