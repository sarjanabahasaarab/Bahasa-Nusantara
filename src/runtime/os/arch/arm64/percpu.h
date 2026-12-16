/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_PERCPU_H
#define NUSANTARA_ARM64_PERCPU_H

#include <stdint.h>

#define NUSANTARA_ARM64_PERCPU_MAGIC UINT64_C(0x4e55534150435255)
#define NUSANTARA_ARM64_PERCPU_VERSION 1u
#define NUSANTARA_ARM64_PERCPU_BOUND 0x01u
#define NUSANTARA_ARM64_PERCPU_READY 0x02u

typedef enum nusantara_arm64_percpu_status {
    NUSANTARA_ARM64_PERCPU_OK = 0,
    NUSANTARA_ARM64_PERCPU_INVALID_ARGUMENT,
    NUSANTARA_ARM64_PERCPU_INVALID_STATE,
    NUSANTARA_ARM64_PERCPU_NOT_READY
} nusantara_arm64_percpu_status_t;

/*
 * Stable CPU-local storage. The first member enforces 16-byte structure
 * alignment under C11. Referenced objects must outlive this CPU's dispatch.
 */
typedef struct nusantara_arm64_percpu {
    _Alignas(16) uint64_t magic;
    uint32_t version;
    uint32_t logical_id;
    uint32_t flags;
    uint32_t reserved;
    void *exception_router;
    void *irq_scheduler;
    void *syscall_service;
    uintptr_t exception_stack_top;
} nusantara_arm64_percpu_t;

nusantara_arm64_percpu_status_t nusantara_arm64_percpu_prepare(
    nusantara_arm64_percpu_t *cpu, uint32_t logical_id);

nusantara_arm64_percpu_status_t nusantara_arm64_percpu_bind(
    nusantara_arm64_percpu_t *cpu, void *exception_router,
    void *irq_scheduler, void *syscall_service,
    uintptr_t exception_stack_top);

nusantara_arm64_percpu_status_t nusantara_arm64_percpu_mark_ready(
    nusantara_arm64_percpu_t *cpu);

int nusantara_arm64_percpu_validate(const nusantara_arm64_percpu_t *cpu);
nusantara_arm64_percpu_t *nusantara_arm64_percpu_current(void);
nusantara_arm64_percpu_status_t nusantara_arm64_percpu_set_current(
    nusantara_arm64_percpu_t *cpu);

#endif
