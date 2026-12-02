# Phase 190 — Task Lifecycle and Reclamation Guard

## Status

**Partial hardening; not an SMP lifecycle-completion claim.** This phase adds a scheduler-level guard and host regression test. It does not yet implement remote-wakeup cancellation, cross-CPU acknowledgements, or proof that a hardware stack has been switched before memory reclamation.

## Confirmed hazard

The generic scheduler previously allowed release_terminated() to clear any TERMINATED slot, including the slot still named by scheduler.current. When no replacement task was runnable, that slot could still represent the current execution context. Clearing its metadata could discard the saved stack pointer and architecture context while the CPU had not selected another task.

## Change in this phase

- release_terminated() now rejects reclamation while the target slot is still the scheduler's current slot.
- A terminated current task remains unreclaimable when scheduling returns NO_RUNNABLE_TASK.
- A replacement task must be selected before the generic scheduler will permit slot release.
- A strict host regression test covers both the no-runnable case and the replacement-selection case.
- The ARM64 Phase 104 workflow runs the Phase 190 host contract test.

## Important boundary

A scheduler selection is not proof that the assembly exception-return path has completed the stack/context handoff. The caller must defer freeing a terminated task's stack and architecture resources until execution is demonstrably running on a different context. This phase does not provide that post-switch acknowledgement, does not authorize cross-CPU mutation of another CPU's run queue, and does not yet solve stale remote-wakeup queue entries or task-handle generation.

## Required follow-up

1. Add an owner-CPU post-switch/quiescence protocol that can only be acknowledged after execution resumes on the replacement context.
2. Make process/task reaping require that acknowledgement before freeing stack, address-space, or architecture context resources.
3. Give remote-wakeup handles owner identity plus a non-reusable generation, and define ACCEPT / RETRY / DISCARD semantics without allowing stale IDs to alias new tasks.
4. Prove the full sequence with QEMU -smp 2: remote wakeup, target-owner dispatch, exception-return reschedule, post-switch acknowledgement, and safe reclamation.

Until those items are complete, NUSANTARA OS must not claim SMP-safe task destruction or end-to-end remote scheduling.


## Phase 191 — Explicit post-switch acknowledgement

The scheduler now records whether a terminated task has been acknowledged as quiescent. A task terminated while it is not the current scheduler context is marked acknowledged immediately; a task terminated while current remains pinned. The owning-CPU scheduler-local wrapper exposes an acknowledgement operation which checks CPU ownership and requires a different RUNNING task to be current. Only then can the terminated slot be released.

**Critical integration contract:** the acknowledgement call must be made only after the processor has actually resumed execution on the replacement task's stack (for example, from a later exception/maintenance path running in that task context). Calling it immediately after selecting a frame but before exception return violates the contract. Host tests validate the state machine only; they do not prove a hardware stack switch. Process reaping must not call this API speculatively.


## Idle-stack handoff

A terminated current task with no READY task cannot be acknowledged as a task-to-task switch. The scheduler now exposes a separate idle acknowledgement. It requires the terminated task to remain current and the run queue to contain no READY/RUNNING task, then clears scheduler.current and marks the task quiescent. The owning-CPU wrapper additionally checks CPU identity. This call is valid only after the architecture has actually resumed on the kernel idle stack; invoking it directly after `process_scheduler_exit()` but before the stack handoff is not valid. Host tests model this post-handoff point.
