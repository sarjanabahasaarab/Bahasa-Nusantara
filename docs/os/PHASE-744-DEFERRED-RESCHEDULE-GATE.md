# Phase 744 — Deferred x86-64 reschedule gate

## Implemented

- Adds a small per-CPU latch for deferred scheduler requests.
- Repeated timer/interrupt requests coalesce into one pending reschedule.
- A safe kernel execution point consumes and clears the request exactly once.
- Rejects invalid state rather than silently normalizing corrupted gate data.
- Adds a hosted regression test for empty, repeated, consumed, and invalid states.

## Required integration contract

The timer interrupt may call `nus_x86_64_reschedule_gate_request()` on its own CPU.
It must not call the cooperative `nus_x86_64_context_switch()` directly from an
interrupt frame. The kernel must consume the latch only after returning to a
safe task-stack boundary, with local interrupts disabled during consume and
dispatch. Each CPU must own a distinct gate.

## Not claimed

This phase does not install a timer, program APIC/PIT, save a complete interrupt
register frame, perform IRQ-return stack switching, or enable preemptive
multitasking. The latch is a safe handoff primitive, not proof of hardware
preemption or Ring 3 execution.
