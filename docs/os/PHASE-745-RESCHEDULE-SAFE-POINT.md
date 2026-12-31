# Phase 745 — Deferred reschedule safe point

## Implemented

- Adds a safe-point coordinator that consumes the per-CPU reschedule latch.
- Calls a supplied dispatcher only when a request is pending.
- Requeues the request if dispatch reports that handoff did not complete.
- Tests empty, successful, failed-and-retried, and invalid-state paths.

## Integration contract

The callback must invoke the native scheduler/TSS handoff only from a serialized
kernel task-stack safe point, with local interrupts disabled around gate
consumption and scheduler state mutation. The interrupt handler only sets the
gate. It must never invoke this callback or a cooperative context switch.

## Limits

This is orchestration and regression coverage only. It does not install an IRQ
stub, save/restore interrupt register frames, configure APIC/PIT, or provide
hardware preemption. A caller must supply a correct dispatcher and safe-point
entry path before this primitive is used in the running kernel.
