# Phase 740 — Native kernel-thread context preparation

## Implemented

- Builds an initial x86-64 cooperative context on a caller-owned kernel stack.
- Enforces 16-byte stack-top alignment and lays out an entry address followed by
  a non-returning exit trampoline address. After the context switch return,
  the entry function observes the System V AMD64 function-entry stack alignment.
- Binds the initialized context to the existing native scheduler through its
  architecture_context and saved_stack_pointer fields.
- If scheduler registration fails, the context is cleared and no task is added.

## Ownership and safety

The caller owns and pins the stack and context memory and serializes scheduler
mutations. Entry and exit trampoline must not return normally. This phase does
not invoke the context switch, change CR3/TSS/GS, implement idle-task handoff,
timer preemption, interrupt frames, FPU/SIMD save/restore, or start userspace.
The scheduler task-selection contract remains the existing source of truth.

## Validation

The host test verifies stack layout, ABI alignment, invalid stack rejection,
task registration, unique IDs, and scheduler selection using the existing
scheduler implementation. This is not a hardware boot or Ring-3 execution test.
