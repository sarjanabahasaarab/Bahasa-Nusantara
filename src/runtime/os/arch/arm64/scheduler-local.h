/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SCHEDULER_LOCAL_H
#define NUSANTARA_ARM64_SCHEDULER_LOCAL_H

#include "percpu.h"
#include "remote-wakeup.h"
#include "../../scheduler/scheduler.h"

#define NUSANTARA_ARM64_SCHEDULER_LOCAL_MAGIC UINT64_C(0x4e555341534c4f43)
#define NUSANTARA_ARM64_SCHEDULER_LOCAL_VERSION 1u

typedef enum nusantara_arm64_scheduler_local_status {
    NUSANTARA_ARM64_SCHEDULER_LOCAL_OK = 0,
    NUSANTARA_ARM64_SCHEDULER_LOCAL_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SCHEDULER_LOCAL_INVALID_STATE,
    NUSANTARA_ARM64_SCHEDULER_LOCAL_WRONG_CPU,
    NUSANTARA_ARM64_SCHEDULER_LOCAL_NOT_BOUND,
    NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR
} nusantara_arm64_scheduler_local_status_t;

typedef struct nusantara_arm64_scheduler_local {
    _Alignas(16) uint64_t magic;
    uint32_t version;
    uint32_t logical_cpu_id;
    nusantara_arm64_percpu_t *cpu;
    nusantara_os_scheduler_t *scheduler;
} nusantara_arm64_scheduler_local_t;

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_prepare(
    nusantara_arm64_scheduler_local_t *local,
    nusantara_arm64_percpu_t *cpu,
    nusantara_os_scheduler_t *scheduler);

int nusantara_arm64_scheduler_local_validate_current(
    const nusantara_arm64_scheduler_local_t *local);

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_add(
    nusantara_arm64_scheduler_local_t *local,
    uintptr_t stack_pointer, void *architecture_context,
    uint32_t quantum, uint64_t *task_id);

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_schedule(
    nusantara_arm64_scheduler_local_t *local,
    nusantara_os_task_t **next);

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_tick(
    nusantara_arm64_scheduler_local_t *local,
    nusantara_os_task_t **next);

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_block(
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id);

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_unblock(
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id);

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_terminate(
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id);

/*
 * Owner-CPU callback for remote-wakeup dispatch. READY/RUNNING requests are
 * idempotently accepted; BLOCKED tasks are made READY; stale/terminal IDs are
 * discarded. A non-owner or unbound invocation is retryable and never mutates
 * a scheduler from the wrong CPU.
 */
nusantara_arm64_remote_wakeup_result_t
nusantara_arm64_scheduler_local_remote_wakeup(
    void *context, uint64_t task_id);

/* Invoke only from the replacement task context after the architectural switch. */
nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_acknowledge_switch(
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id);

/* Invoke only after the owner CPU has resumed on its kernel idle stack. */
nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_acknowledge_idle(
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id);

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_release_terminated(
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id);

#endif
