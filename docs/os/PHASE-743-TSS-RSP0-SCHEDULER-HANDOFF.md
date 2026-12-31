# Phase 743 — TSS.RSP0 scheduler handoff

## Implemented

- Adds an architecture adapter that selects the next native scheduler task.
- Resolves the selected task's dedicated kernel stack top.
- Validates nonzero 16-byte-aligned stack top before touching TSS state.
- Installs the next stack top through a caller-supplied per-CPU TSS adapter.
- Performs x86-64 context switching only after successful RSP0 update.
- Leaves scheduler task selection and stack ownership with their existing owners.

## Integration contract

The RSP0 adapter should call the installed per-CPU
nus_x86_64_native_gdt_tss_set_rsp0() implementation. The stack resolver must
return the selected task's actual mapped, writable, pinned ring-0 stack top.
No generic fallback stack or guessed address is accepted. Callers serialize
scheduler operations and must not migrate this scheduler across CPUs without
per-CPU TSS state.

## Limitations

This phase does not install GDT/TSS itself, change CR3, implement idle handoff,
timer interrupt/preemption, SMP synchronization, FPU/SIMD state, or enter Ring 3.
The host test validates ordering and failure handling using test callbacks;
hardware TSS loading still requires QEMU/hardware integration.
