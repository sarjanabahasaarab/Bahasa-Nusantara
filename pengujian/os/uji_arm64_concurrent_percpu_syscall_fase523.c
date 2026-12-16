/* SPDX-License-Identifier: Apache-2.0 */
#include "exception-router.h"
#include "percpu.h"
#include "user-syscall.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

#define ITERATIONS 10000u

typedef struct cpu_probe {
    uint64_t marker;
    unsigned writes;
} cpu_probe_t;

typedef struct worker_args {
    nusantara_arm64_percpu_t *cpu;
    cpu_probe_t *probe;
    atomic_int *failed;
    uint32_t logical_id;
} worker_args_t;

static int validate_user_range(void *context, uintptr_t address, size_t length)
{
    (void)context;
    return address == (uintptr_t)0x4000u && length == 5u;
}

static int64_t write_user(void *context, uintptr_t address, size_t length)
{
    cpu_probe_t *probe = (cpu_probe_t *)context;
    (void)address;
    ++probe->writes;
    return (int64_t)(probe->marker + length);
}

static int64_t exit_user(void *context, int status)
{
    (void)context;
    return status;
}

static int64_t yield_user(void *context)
{
    (void)context;
    return 0;
}

static int64_t getpid_user(void *context)
{
    cpu_probe_t *probe = (cpu_probe_t *)context;
    return (int64_t)probe->marker;
}

static nusantara_arm64_exception_frame_t *irq_handler(
    void *context, nusantara_arm64_exception_frame_t *frame)
{
    (void)context;
    return frame;
}

static void *cpu_worker(void *opaque)
{
    worker_args_t *args = (worker_args_t *)opaque;
    _Alignas(16) nusantara_arm64_exception_frame_t frame = {0};
    unsigned i;

    if (nusantara_arm64_percpu_set_current(args->cpu) !=
        NUSANTARA_ARM64_PERCPU_OK) {
        atomic_store_explicit(args->failed, 1, memory_order_release);
        return 0;
    }

    for (i = 0u; i < ITERATIONS; ++i) {
        if (nusantara_arm64_percpu_current() != args->cpu) {
            atomic_store_explicit(args->failed, 1, memory_order_release);
            break;
        }

        frame.vector = 8u;
        frame.esr_el1 = (UINT64_C(0x15) << 26) |
                        NUSANTARA_ARM64_SVC_IMMEDIATE;
        frame.x[8] = NUSANTARA_ARM64_SYSCALL_WRITE;
        frame.x[0] = (uint64_t)0x4000u;
        frame.x[1] = 5u;
        if (nusantara_arm64_exception_dispatch(&frame) != &frame ||
            frame.x[0] != args->probe->marker + 5u) {
            atomic_store_explicit(args->failed, 1, memory_order_release);
            break;
        }

        frame.x[8] = NUSANTARA_ARM64_SYSCALL_GETPID;
        frame.x[0] = UINT64_C(0xdeadbeef);
        if (nusantara_arm64_exception_dispatch(&frame) != &frame ||
            frame.x[0] != args->probe->marker) {
            atomic_store_explicit(args->failed, 1, memory_order_release);
            break;
        }
    }

    if (args->probe->writes != ITERATIONS)
        atomic_store_explicit(args->failed, 1, memory_order_release);
    return 0;
}

static int prepare_cpu(
    nusantara_arm64_percpu_t *cpu,
    nusantara_arm64_exception_router_t *router,
    nusantara_arm64_user_syscall_service_t *service,
    nusantara_arm64_user_syscall_ops_t *ops,
    cpu_probe_t *probe,
    int *irq_storage,
    uintptr_t stack_top,
    uint32_t logical_id)
{
    if (!nusantara_arm64_user_syscall_service_prepare(service, ops) ||
        !nusantara_arm64_exception_router_prepare(
            router, irq_handler, irq_storage,
            nusantara_arm64_user_syscall_service_handle, service) ||
        nusantara_arm64_percpu_prepare(cpu, logical_id) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(
            cpu, router, irq_storage, service, stack_top) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(cpu) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return 0;
    (void)probe;
    return 1;
}

int main(void)
{
    _Alignas(64) static nusantara_arm64_percpu_t cpu0, cpu1;
    static nusantara_arm64_exception_router_t router0, router1;
    static nusantara_arm64_user_syscall_service_t service0, service1;
    static cpu_probe_t probe0 = {100u, 0u}, probe1 = {200u, 0u};
    static int irq0, irq1;
    static nusantara_arm64_user_syscall_ops_t ops0 = {
        &probe0, validate_user_range, write_user, exit_user, yield_user,
        0, 0, getpid_user
    };
    static nusantara_arm64_user_syscall_ops_t ops1 = {
        &probe1, validate_user_range, write_user, exit_user, yield_user,
        0, 0, getpid_user
    };
    atomic_int failed = ATOMIC_VAR_INIT(0);
    worker_args_t args[2] = {
        {&cpu0, &probe0, &failed, 0u},
        {&cpu1, &probe1, &failed, 1u}
    };
    pthread_t threads[2];
    int created0, created1;

    if (!prepare_cpu(&cpu0, &router0, &service0, &ops0, &probe0,
                     &irq0, 0x10000u, 0u) ||
        !prepare_cpu(&cpu1, &router1, &service1, &ops1, &probe1,
                     &irq1, 0x20000u, 1u) ||
        !nusantara_arm64_exception_router_enable_percpu_dispatch()) {
        fputs("Phase 523 ARM64 concurrent syscall dispatch: setup failed\n",
              stderr);
        return 1;
    }

    created0 = pthread_create(&threads[0], 0, cpu_worker, &args[0]) == 0;
    created1 = created0 &&
        pthread_create(&threads[1], 0, cpu_worker, &args[1]) == 0;
    if (!created0 || !created1) {
        if (created0)
            (void)pthread_join(threads[0], 0);
        fputs("Phase 523 ARM64 concurrent syscall dispatch: pthread create failed\n",
              stderr);
        return 1;
    }

    (void)pthread_join(threads[0], 0);
    (void)pthread_join(threads[1], 0);
    if (atomic_load_explicit(&failed, memory_order_acquire) != 0 ||
        probe0.writes != ITERATIONS || probe1.writes != ITERATIONS) {
        fputs("Phase 523 ARM64 concurrent syscall dispatch: isolation regression\n",
              stderr);
        return 1;
    }

    puts("Phase 523 ARM64 concurrent per-CPU syscall dispatch: PASS");
    return 0;
}
