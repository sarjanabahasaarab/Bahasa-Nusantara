/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/arch/x86_64/native-exception-dispatcher.h"
typedef struct fixture{unsigned u,k,c;uint64_t cr2;int ur;}fixture;
static int user(void*p,const nus_x86_64_exception_frame*f,uint64_t c){fixture*x=p;(void)f;x->u++;assert(c==x->cr2);return x->ur;}
static void kernel(void*p,const nus_x86_64_exception_frame*f,uint64_t c){fixture*x=p;(void)f;(void)c;x->k++;}
static uint64_t readcr2(void*p){fixture*x=p;x->c++;return x->cr2;}
static nus_x86_64_exception_frame make(uint64_t v,uint64_t cs){nus_x86_64_exception_frame f;memset(&f,0,sizeof(f));f.vector=v;f.cs=cs;f.rflags=2;return f;}
int main(void){
 fixture x={0};nus_x86_64_user_copy_fault_scope scope;
 nus_x86_64_exception_dispatch_ops o; nus_x86_64_exception_dispatcher d;
 nus_x86_64_exception_frame f;
 x.cr2=0x400008u;x.ur=1;
 nus_x86_64_user_copy_scope_init(&scope);
 o.context=&x;o.handle_user_exception=user;o.handle_kernel_exception=kernel;
 o.read_cr2=readcr2;o.user_copy_scope=&scope;
 memset(&d,0,sizeof(d));
 assert(nus_x86_64_exception_dispatcher_init(&d,&o)==0);
 assert(nus_x86_64_user_copy_scope_begin(&scope,UINT64_C(0xffff800000001000),UINT64_C(0xffff800000001100),0x400000u,16u,NUS_X86_64_USER_COPY_READ)==NUS_X86_64_USER_COPY_FIXUP_OK);
 f=make(14,0x08);f.rip=UINT64_C(0xffff800000001000);
 assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_HANDLED);
 assert(f.rip==UINT64_C(0xffff800000001100));assert(x.k==0&&x.c==1);
 assert(scope.active==0u);
 f=make(14,0x23);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_PROCESS_TERMINATED);assert(x.u==1&&x.k==0&&x.c==2);
 f=make(6,0x08);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_KERNEL_FATAL);assert(x.k==1&&x.c==2);
 f=make(14,0x08);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_KERNEL_FATAL);assert(x.k==2&&x.c==3);
 f=make(32,0x08);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_INVALID_FRAME);
 f=make(6,0x18);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_INVALID_FRAME);
 f=make(6,0x10);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_INVALID_FRAME);
 f=make(6,0x08);f.rflags=0;assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_INVALID_FRAME);
 assert(d.dispatch_count==4&&d.user_fault_count==1&&d.kernel_fault_count==3&&d.rejected_count==4);
 return 0;
}
