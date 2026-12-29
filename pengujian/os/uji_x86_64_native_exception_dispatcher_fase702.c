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
 fixture x={0};x.cr2=0xdeadbeef;x.ur=1;
 nus_x86_64_exception_dispatch_ops o={&x,user,kernel,readcr2};nus_x86_64_exception_dispatcher d;memset(&d,0,sizeof(d));
 nus_x86_64_exception_frame f=make(14,0x23);assert(nus_x86_64_exception_dispatcher_init(&d,&o)==0);
 assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_PROCESS_TERMINATED);assert(x.u==1&&x.k==0&&x.c==1);
 f=make(6,0x08);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_KERNEL_FATAL);assert(x.k==1&&x.c==1);
 f=make(14,0x08);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_KERNEL_FATAL);assert(x.k==2&&x.c==2);
 f=make(32,0x08);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_INVALID_FRAME);
 f=make(6,0x18);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_INVALID_FRAME);\n f=make(6,0x10);assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_INVALID_FRAME);
 f=make(6,0x08);f.rflags=0;assert(nus_x86_64_exception_dispatch_frame(&d,&f)==NUS_X86_64_EXCEPTION_INVALID_FRAME);
 assert(d.dispatch_count==3&&d.user_fault_count==1&&d.kernel_fault_count==2&&d.rejected_count==3);return 0;
}
