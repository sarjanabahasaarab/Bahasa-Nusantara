# Phase 735 — CPU-local Ring-3 handoff binding

## Purpose
Binds a Phase 734 validated launch packet to one initialized x86-64 CPU-local syscall state and its stable GS ABI prefix.

## Checks
- Launch packet is marked validated and contains aligned PML4/kernel-stack values and a user frame with the expected selectors and initial RFLAGS.
- CPU-local state belongs to the requested logical CPU and is idle, with no current task/process recorded.
- CPU-local and GS syscall stack tops exactly match the launch packet.
- GS ABI version, extended-state pointer, CPU identity, and backing CPU-local magic are valid.

## Safety boundary
The function is read-only and produces a handoff plan only. The caller must already be executing on the selected CPU with migration/preemption disabled and serialized CPU-local state. It does not write IA32_GS_BASE or IA32_KERNEL_GS_BASE, switch CR3, mutate TSS, reserve a scheduler task, mask interrupts, or execute IRETQ. A later phase must implement those operations with architecture-specific ordering and rollback.

## Validation
A host regression test covers a valid binding, invalid packet, CPU mismatch, busy CPU-local state, and GS/stack mismatch. CI compiles the helper freestanding and runs the test.
