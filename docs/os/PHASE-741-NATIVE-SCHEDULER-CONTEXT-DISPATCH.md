# Phase 741 — Native scheduler context dispatch

## Implemented

- Adds a narrow cooperative yield adapter between the existing scheduler and
  the x86-64 assembly context-switch routine.
- Validates the selected task's architecture context and saved stack pointer
  before switching.
- Avoids switching when the selected task is already the active context.
- Returns a distinct no-runnable-task result; idle-stack handoff is deliberately
  not faked or conflated with task-to-task dispatch.

## Contract and limitations

The caller must execute on the active task's kernel stack and serialize scheduler
mutations. The scheduler remains responsible for selection. The caller must
provide the exact context object associated with the running task. This phase
does not implement timer interrupt preemption, idle-stack transition, CR3/TSS/GS
switching, FPU/SIMD state, SMP locking, or Ring 3 entry.

## Validation

The host x86-64 test uses the actual assembly context-switch implementation and
checks cooperative stack handoff among bootstrap and two kernel-thread contexts.
This is not a hardware boot or userspace execution test.
