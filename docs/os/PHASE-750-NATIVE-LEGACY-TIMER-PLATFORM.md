# Phase 750 — Native legacy timer platform wiring

## Implemented

- Adds privileged x86-64 INB/OUTB/IO-wait primitives.
- Adds a platform coordinator connecting native PIC 8259, PIT 8254, IDT vector
  32, timer IRQ0 bridge, and the deferred reschedule gate.
- Requires a platform callback to confirm local interrupts are disabled.
- Programs PIT and installs the IDT before unmasking IRQ0; unmask is last.
- Uses PIC IRQ0 EOI in the timer bridge.

## Critical integration contract

The caller must provide a valid, writable IDT table address, a correct IDT
loader callback (LIDT), initialized GDT/TSS and kernel interrupt stack, valid
exception gates, and an initialized per-CPU reschedule gate. The caller must
keep local interrupts disabled throughout startup. This module does not
enable interrupts (STI) and does not switch scheduler contexts from IRQ.

The test script performs freestanding compilation only. The hosted test
validates precondition rejection before any privileged operation. No claim of
hardware IRQ delivery or QEMU timer operation is made.

## Follow-up

Wire this coordinator into the actual BSP boot path only after verifying the
boot path's IDT storage lifetime, GDT/TSS readiness, and interrupt-state
contract. Then run QEMU with serial tick sentinels and a bounded timeout.
