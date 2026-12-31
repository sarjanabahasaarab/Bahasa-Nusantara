# Phase 752 — Testable native timer platform integration

## Changes

- Adds an injectable legacy I/O contract for the native timer platform.
- Keeps the production entry point unchanged; it supplies real x86 port-I/O
  callbacks and the assembly IRQ0 stub.
- Adds an explicit handler address to the injectable path so hosted tests can
  use a canonical kernel address without executing privileged instructions.
- Tests full startup ordering: PIC remap and masking, PIT programming, timer
  vector installation, timer IRQ state initialization, and IRQ0 unmask last.
- Tests that a pre-existing exception gate and IST index remain unchanged.
- Dispatches a synthetic IRQ0 frame and verifies tick accounting, PIC EOI,
  and deferred reschedule-gate request.

## Safety boundary

The hosted test verifies orchestration and callback order, not physical PIT
frequency accuracy, electrical interrupt delivery, or QEMU/real-hardware IRQ
delivery. Production startup still requires local interrupts disabled,
a valid active GDT/TSS/IDT mapping, a mapped IRQ0 assembly stub, and a live
per-CPU reschedule gate. The platform does not execute a context switch in
interrupt context.
