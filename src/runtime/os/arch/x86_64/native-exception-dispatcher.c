/* SPDX-License-Identifier: Apache-2.0 */
#include "native-exception-dispatcher.h"

static int frame_valid(const nus_x86_64_exception_frame *f) {
    uint64_t cpl;
    uint16_t selector;
    if (f == 0 || f->vector > 31u) return 0;
    selector = (uint16_t)(f->cs & UINT64_C(0xfff8));
    cpl = f->cs & UINT64_C(3);
    if (cpl == 0u) {
        if (selector != NUS_X86_64_KERNEL_CODE_SELECTOR) return 0;
    } else if (cpl == 3u) {
        if (selector != (NUS_X86_64_USER_CODE_SELECTOR & UINT16_C(0xfff8))) return 0;
    } else {
        return 0;
    }
    if ((f->rflags & UINT64_C(2)) == 0u) return 0;
    return 1;
}

int nus_x86_64_exception_dispatcher_init(
    nus_x86_64_exception_dispatcher *d,
    const nus_x86_64_exception_dispatch_ops *o) {
    if (d == 0 || o == 0 || o->handle_user_exception == 0 ||
        o->handle_kernel_exception == 0 || o->read_cr2 == 0) return -1;
    d->ops = o;
    d->dispatch_count = 0u;
    d->user_fault_count = 0u;
    d->kernel_fault_count = 0u;
    d->rejected_count = 0u;
    d->initialized = 1u;
    return 0;
}

nus_x86_64_exception_disposition nus_x86_64_exception_dispatch_frame(
    nus_x86_64_exception_dispatcher *d,
    nus_x86_64_exception_frame *f) {
    uint64_t cr2 = 0u;
    int user, handled;
    uint64_t fixup_ip = 0u;
    if (d == 0 || d->initialized != 1u || d->ops == 0 || !frame_valid(f)) {
        if (d != 0) d->rejected_count++;
        return NUS_X86_64_EXCEPTION_INVALID_FRAME;
    }
    d->dispatch_count++;
    if (f->vector == 14u) cr2 = d->ops->read_cr2(d->ops->context);
    user = (f->cs & UINT64_C(3)) == 3u;
    if (user) {
        d->user_fault_count++;
        handled = d->ops->handle_user_exception(d->ops->context, f, cr2);
        return handled ? NUS_X86_64_EXCEPTION_PROCESS_TERMINATED
                       : NUS_X86_64_EXCEPTION_KERNEL_FATAL;
    }
    d->kernel_fault_count++;
    if (f->vector == 14u && d->ops->user_copy_scope != 0 &&
        nus_x86_64_user_copy_page_fault(
            d->ops->user_copy_scope, f->rip, cr2, f->error_code,
            (uint16_t)f->cs, &fixup_ip) == NUS_X86_64_USER_COPY_FIXUP_OK) {
        f->rip = fixup_ip;
        if (nus_x86_64_user_copy_scope_end(d->ops->user_copy_scope) ==
            NUS_X86_64_USER_COPY_FIXUP_OK)
            return NUS_X86_64_EXCEPTION_HANDLED;
        return NUS_X86_64_EXCEPTION_KERNEL_FATAL;
    }
    d->ops->handle_kernel_exception(d->ops->context, f, cr2);
    return NUS_X86_64_EXCEPTION_KERNEL_FATAL;
}
