# Phase 753 — Link native x86-64 timer subsystem

## Changes

The native kernel build pipeline now compiles and links the following existing
native timer components into the x86-64 payload:

- Native IDT metadata/attachment implementation.
- Timer IDT vector configuration.
- PIC 8259 controller.
- PIT 8254 channel 0 driver.
- Per-CPU deferred reschedule gate.
- Timer IRQ dispatch and IRQ0 assembly entry stub.
- Legacy timer platform coordinator and privileged port-I/O primitives.

The build manifest records the linked components and the runtime activation
boundary. CI verifies the corresponding native symbols are present.

## Runtime boundary

This phase deliberately does not call the legacy timer platform startup from
the BSP boot callback. The bootstrap's live IDT storage and descriptor-table
lifetime have not yet been bridged into the C platform coordinator. The
coordinator also requires a persistent platform object, a per-CPU reschedule
gate, a valid kernel interrupt stack/TSS, and a safe boot-time interrupt-state
contract. Linking these components is not evidence that IRQ0 is enabled or
delivered.

## Validation

The Phase 597 native kernel build workflow compiles and links the timer
subsystem, checks required symbols, and verifies the manifest reports
`nativeLegacyTimerSubsystemInvokedAtRuntime: false`.
