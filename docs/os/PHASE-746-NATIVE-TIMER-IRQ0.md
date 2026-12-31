# Phase 746 — Native x86-64 timer IRQ0 bridge

## Implemented

- Adds a dedicated IRQ0 vector-32 assembly entry with normalized frame prefix.
- Preserves all general-purpose registers, aligns the C call stack, and returns
  with IRETQ.
- Adds a one-shot C bridge that counts timer ticks, invokes platform EOI, and
  requests deferred rescheduling through the CPU-local gate.
- Adds hosted callback tests and assembly-symbol validation.

## Integration requirements

- Install `nus_x86_64_timer_irq0_stub` at IDT vector 32 before unmasking IRQ0.
- Configure and calibrate PIT 8254 or another source separately.
- The EOI callback must acknowledge the actual interrupt controller (PIC or APIC)
  used by the platform.
- The gate and timer bridge are CPU-local. This implementation is a BSP/legacy
  IRQ0 contract; do not share the singleton bridge across CPUs.
- Enable the interrupt only after IDT, GDT/TSS, stack, bridge, and EOI callback
  are valid.

## Safety boundary

The handler never invokes the scheduler or context switch. It only accounts a
tick, acknowledges the interrupt, and requests deferred rescheduling. A safe
kernel boundary must consume the gate and dispatch later.

This phase does not program PIT/APIC hardware, install the IDT gate, remap PIC,
or claim QEMU timer delivery. The test validates callback logic and assembly
object construction, not privileged execution.
