/* SPDX-License-Identifier: Apache-2.0 */
#include "percpu.h"
#include <stddef.h>

#if !defined(__aarch64__)
/* Each host thread models one PE; a process-global pointer races in SMP tests. */
static _Thread_local nusantara_arm64_percpu_t *host_current_cpu;
#endif

_Static_assert(_Alignof(nusantara_arm64_percpu_t) >= 16u,
               "ARM64 per-CPU structure must be 16-byte aligned");

int nusantara_arm64_percpu_validate(const nusantara_arm64_percpu_t *cpu)
{
    if (cpu == 0 || (((uintptr_t)cpu & 0x0fu) != 0u))
        return 0;
    if (cpu->magic != NUSANTARA_ARM64_PERCPU_MAGIC ||
        cpu->version != NUSANTARA_ARM64_PERCPU_VERSION ||
        (cpu->flags & ~(NUSANTARA_ARM64_PERCPU_BOUND |
                        NUSANTARA_ARM64_PERCPU_READY)) != 0u)
        return 0;
    if ((cpu->flags & NUSANTARA_ARM64_PERCPU_READY) != 0u &&
        (cpu->flags & NUSANTARA_ARM64_PERCPU_BOUND) == 0u)
        return 0;
    if ((cpu->flags & NUSANTARA_ARM64_PERCPU_BOUND) != 0u &&
        (cpu->exception_router == 0 || cpu->irq_scheduler == 0 ||
         cpu->syscall_service == 0 || cpu->exception_stack_top == 0u ||
         (cpu->exception_stack_top & 0x0fu) != 0u))
        return 0;
    return 1;
}

nusantara_arm64_percpu_status_t nusantara_arm64_percpu_prepare(
    nusantara_arm64_percpu_t *cpu, uint32_t logical_id)
{
    if (cpu == 0 || (((uintptr_t)cpu & 0x0fu) != 0u))
        return NUSANTARA_ARM64_PERCPU_INVALID_ARGUMENT;
    cpu->magic = NUSANTARA_ARM64_PERCPU_MAGIC;
    cpu->version = NUSANTARA_ARM64_PERCPU_VERSION;
    cpu->logical_id = logical_id;
    cpu->flags = 0u;
    cpu->reserved = 0u;
    cpu->exception_router = 0;
    cpu->irq_scheduler = 0;
    cpu->syscall_service = 0;
    cpu->exception_stack_top = 0u;
    return NUSANTARA_ARM64_PERCPU_OK;
}

nusantara_arm64_percpu_status_t nusantara_arm64_percpu_bind(
    nusantara_arm64_percpu_t *cpu, void *exception_router,
    void *irq_scheduler, void *syscall_service,
    uintptr_t exception_stack_top)
{
    if (!nusantara_arm64_percpu_validate(cpu) ||
        exception_router == 0 || irq_scheduler == 0 ||
        syscall_service == 0 || exception_stack_top == 0u ||
        (exception_stack_top & 0x0fu) != 0u)
        return NUSANTARA_ARM64_PERCPU_INVALID_ARGUMENT;
    if ((cpu->flags & NUSANTARA_ARM64_PERCPU_READY) != 0u)
        return NUSANTARA_ARM64_PERCPU_INVALID_STATE;
    cpu->exception_router = exception_router;
    cpu->irq_scheduler = irq_scheduler;
    cpu->syscall_service = syscall_service;
    cpu->exception_stack_top = exception_stack_top;
    cpu->flags |= NUSANTARA_ARM64_PERCPU_BOUND;
    return NUSANTARA_ARM64_PERCPU_OK;
}

nusantara_arm64_percpu_status_t nusantara_arm64_percpu_mark_ready(
    nusantara_arm64_percpu_t *cpu)
{
    if (!nusantara_arm64_percpu_validate(cpu))
        return NUSANTARA_ARM64_PERCPU_INVALID_ARGUMENT;
    if ((cpu->flags & NUSANTARA_ARM64_PERCPU_BOUND) == 0u)
        return NUSANTARA_ARM64_PERCPU_NOT_READY;
    cpu->flags |= NUSANTARA_ARM64_PERCPU_READY;
    return NUSANTARA_ARM64_PERCPU_OK;
}

nusantara_arm64_percpu_status_t nusantara_arm64_percpu_set_current(
    nusantara_arm64_percpu_t *cpu)
{
    if (!nusantara_arm64_percpu_validate(cpu))
        return NUSANTARA_ARM64_PERCPU_INVALID_ARGUMENT;
    if ((cpu->flags & NUSANTARA_ARM64_PERCPU_READY) == 0u)
        return NUSANTARA_ARM64_PERCPU_NOT_READY;
#if defined(__aarch64__)
    __asm__ volatile("msr tpidr_el1, %0\n\tisb" :: "r"(cpu) : "memory");
#else
    host_current_cpu = cpu;
#endif
    return NUSANTARA_ARM64_PERCPU_OK;
}

nusantara_arm64_percpu_t *nusantara_arm64_percpu_current(void)
{
#if defined(__aarch64__)
    nusantara_arm64_percpu_t *cpu;
    __asm__ volatile("mrs %0, tpidr_el1" : "=r"(cpu));
    return nusantara_arm64_percpu_validate(cpu) &&
           (cpu->flags & NUSANTARA_ARM64_PERCPU_READY) != 0u ? cpu : 0;
#else
    return nusantara_arm64_percpu_validate(host_current_cpu) &&
           (host_current_cpu->flags & NUSANTARA_ARM64_PERCPU_READY) != 0u
           ? host_current_cpu : 0;
#endif
}
