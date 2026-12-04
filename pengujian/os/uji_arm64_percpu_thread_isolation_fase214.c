/* SPDX-License-Identifier: Apache-2.0 */
#include "percpu.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

typedef struct worker_args {
    nusantara_arm64_percpu_t *cpu;
    atomic_uint *ready_count;
    atomic_int *failed;
} worker_args_t;

static void *cpu_worker(void *opaque)
{
    worker_args_t *args = (worker_args_t *)opaque;
    if (nusantara_arm64_percpu_set_current(args->cpu) !=
        NUSANTARA_ARM64_PERCPU_OK) {
        atomic_store_explicit(args->failed, 1, memory_order_release);
    }
    (void)atomic_fetch_add_explicit(args->ready_count, 1u,
                                    memory_order_acq_rel);
    while (atomic_load_explicit(args->ready_count, memory_order_acquire) < 2u) {
        /* Both simulated PEs must be installed before either checks identity. */
    }
    if (nusantara_arm64_percpu_current() != args->cpu) {
        atomic_store_explicit(args->failed, 1, memory_order_release);
    }
    return 0;
}

static int prepare_cpu(nusantara_arm64_percpu_t *cpu, uint32_t logical_id,
                       int *router, int *irq, int *syscall, uintptr_t stack)
{
    return nusantara_arm64_percpu_prepare(cpu, logical_id) ==
               NUSANTARA_ARM64_PERCPU_OK &&
           nusantara_arm64_percpu_bind(cpu, router, irq, syscall, stack) ==
               NUSANTARA_ARM64_PERCPU_OK &&
           nusantara_arm64_percpu_mark_ready(cpu) ==
               NUSANTARA_ARM64_PERCPU_OK;
}

int main(void)
{
    _Alignas(64) static nusantara_arm64_percpu_t cpu0, cpu1;
    static int router0, irq0, syscall0, router1, irq1, syscall1;
    atomic_uint ready_count = ATOMIC_VAR_INIT(0u);
    atomic_int failed = ATOMIC_VAR_INIT(0);
    worker_args_t args[2] = {
        {&cpu0, &ready_count, &failed},
        {&cpu1, &ready_count, &failed}
    };
    pthread_t threads[2];

    if (!prepare_cpu(&cpu0, 0u, &router0, &irq0, &syscall0, 0x10000u) ||
        !prepare_cpu(&cpu1, 1u, &router1, &irq1, &syscall1, 0x20000u)) {
        fputs("Phase 214 ARM64 host per-CPU: setup failed\n", stderr);
        return 1;
    }
    if (nusantara_arm64_percpu_current() != 0) {
        fputs("Phase 214 ARM64 host per-CPU: main thread was not isolated\n",
              stderr);
        return 1;
    }
    {
        const int first_created =
            pthread_create(&threads[0], 0, cpu_worker, &args[0]) == 0;
        const int second_created = first_created &&
            pthread_create(&threads[1], 0, cpu_worker, &args[1]) == 0;
        if (!first_created || !second_created) {
            /* Release a first worker if creation of the second one fails. */
            atomic_store_explicit(&ready_count, 2u, memory_order_release);
            if (first_created)
                (void)pthread_join(threads[0], 0);
            fputs("Phase 214 ARM64 host per-CPU: pthread creation failed\\n",
                  stderr);
            return 1;
        }
    }
    (void)pthread_join(threads[0], 0);
    (void)pthread_join(threads[1], 0);
    if (atomic_load_explicit(&failed, memory_order_acquire) != 0) {
        fputs("Phase 214 ARM64 host per-CPU: CPU identity leaked across threads\n",
              stderr);
        return 1;
    }
    if (nusantara_arm64_percpu_current() != 0) {
        fputs("Phase 214 ARM64 host per-CPU: worker state leaked to main thread\n",
              stderr);
        return 1;
    }
    puts("Phase 214 ARM64 host per-CPU thread isolation: PASS");
    return 0;
}
