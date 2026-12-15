# Phase 189 — Safe Exception-Return Reschedule Hook

## Goal

Provide a CPU-local policy hook at the final C-level exception-dispatch boundary. IRQ/IPI and syscall handlers may record work or update scheduler state, but the hook is the designated point to choose which saved exception frame the assembly restore path will consume.

## Contract

- Bind the hook during serialized boot/CPU setup, before the CPU is marked READY and before exception dispatch is enabled.
- The hook belongs to the CPU-local exception router; its context and code must remain valid and immutable for that CPU's dispatch lifetime.
- The hook receives the frame selected by the IRQ or syscall handler and may return that frame or another validated, aligned saved frame owned by the same CPU.
- Returning NULL fails closed through the existing exception-dispatch contract.
- The hook must not execute ERET, switch stacks directly, release task stacks, or mutate another CPU's run queue.
- Actual architectural restoration remains in `exception-vectors.S`, after `nusantara_arm64_exception_dispatch()` returns.

## Implementation

`nusantara_arm64_exception_router_bind_return_hook()` binds an optional CPU-local callback. The router invokes it after a supported IRQ/SVC handler returns a frame and immediately before returning the selected frame to the common exception dispatcher. This makes frame selection explicit and separates interrupt service from the final scheduling policy decision.

## Validation

The Phase 176 per-CPU dispatch host test now verifies that:
- CPU0's hook runs after CPU0 IRQ handling and may annotate/select the returned frame.
- CPU1's router does not invoke CPU0's hook.
- CPU0's hook is not called for CPU1 syscall dispatch.
- CPU0's hook runs after CPU0 syscall dispatch.
- Existing cross-CPU context mismatch and invalid-current-CPU checks still fail closed.

This is a safe exception-return extension point, not a claim that remote wakeup is fully integrated into scheduler lifecycle or that QEMU `-smp 2` has proved cross-CPU task migration. A later integration step must bind a CPU-local scheduler policy hook that consumes a pending reschedule request and validates the selected task/frame ownership.
