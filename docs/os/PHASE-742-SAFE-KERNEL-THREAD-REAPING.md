# Phase 742 — Safe kernel-thread termination and reaping

## Implemented

- Adds an architecture lifecycle adapter over the existing native scheduler.
- Separates termination from resource release.
- Requires scheduler switch acknowledgement before reaping.
- Rejects reaping while the terminated task is still the scheduler's current task.
- Checks that the caller supplied the expected architecture-context identity.
- Keeps the scheduler tombstone when the resource-release callback fails, allowing
  a retry without making the task runnable or losing its task ID.
- Supports the existing idle acknowledgement contract when no runnable task remains.

## Resource ownership contract

The caller owns context and stack allocation. The release callback must be
idempotent when it can fail after partial cleanup. It runs only after the
scheduler confirms the task is no longer executing on its own stack. Scheduler
mutations must be serialized. This module does not free memory itself and does
not implement an idle CPU loop, timer preemption, SMP synchronization, CR3/TSS
switching, or userspace process teardown.

## Validation

The host test verifies rejection before switch acknowledgement, retry after a
resource-release failure, identity checks, idle acknowledgement, and final
scheduler record removal. This is a lifecycle contract test, not a hardware
boot test.
