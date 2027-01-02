/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <setjmp.h>
#include <stdint.h>
#include "native-exception-bridge.h"

static jmp_buf fatal_jump;
typedef struct fixture {
    nus_x86_64_exception_dispatcher dispatcher;
    uint64_t cr2;
    unsigned user_calls, kernel_calls, fatal_calls, resolve_calls;
} fixture;

static int user_fault(void *p, const nus_x86_64_exception_frame *f, uint64_t address) {
    fixture *x=(fixture *)p; (void)f; (void)address; x->user_calls++; return 1;
}
static void kernel_fault(void *p, const nus_x86_64_exception_frame *f, uint64_t address) {
    fixture *x=(fixture *)p; (void)f; (void)address; x->kernel_calls++;
}
static uint64_t read_cr2(void *p) { return ((fixture *)p)->cr2; }
static nus_x86_64_exception_dispatcher *resolve(void *p) {
    fixture *x=(fixture *)p; x->resolve_calls++; return &x->dispatcher;
}
static void fatal(void *p, const nus_x86_64_exception_frame *f,
                  nus_x86_64_exception_disposition d) {
    fixture *x=(fixture *)p; (void)f; (void)d; x->fatal_calls++; longjmp(fatal_jump,1);
}
int main(void) {
    fixture x={0};
    nus_x86_64_exception_dispatch_ops dispatch_ops={&x,user_fault,kernel_fault,read_cr2,0};
    nus_x86_64_exception_bridge_ops bridge_ops={&x,resolve,fatal};
    nus_x86_64_exception_frame frame={0};
    assert(nus_x86_64_exception_dispatcher_init(&x.dispatcher,&dispatch_ops)==0);
    assert(nus_x86_64_exception_bridge_install(&bridge_ops)==0);
    assert(nus_x86_64_exception_bridge_install(&bridge_ops)!=0);
    frame.vector=14u; frame.cs=NUS_X86_64_USER_CODE_SELECTOR; frame.rflags=2u;
    x.cr2=UINT64_C(0x12345000);
    if (setjmp(fatal_jump)==0) nus_x86_64_exception_dispatch(&frame);
    assert(x.resolve_calls==1u && x.user_calls==1u && x.fatal_calls==1u);
    assert(x.dispatcher.user_fault_count==1u);
    return 0;
}
