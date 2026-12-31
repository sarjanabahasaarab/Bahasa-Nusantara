# Phase 754 — Native IDT identity-address validation

## Finding

The bootstrap descriptor tables are placed in low identity-mapped physical
memory (IDT at 0x0021A000; IDTR storage at 0x0021B000). The native IDT helper
previously accepted only high-half canonical addresses. The IRQ0 assembly
handler is also linked into the low physical native payload. That made the
existing IDT helper incompatible with the bootstrap address model even though
the platform code was linked.

## Change

- Extend IDT operations with an optional `validate_kernel_range` callback.
- High-half canonical kernel addresses retain the existing acceptance path.
- Low identity-mapped table addresses require an explicit writable-range
  validation callback.
- Low identity-mapped interrupt handlers require an explicit executable-range
  validation callback.
- Addresses without proof are rejected; the helper does not assume that low
  memory is mapped or executable.

## Validation

A hosted regression covers the bootstrap IDT address and low native handler
address, rejects an unvalidated low address, and verifies the installed IDTR
base and limit.

## Boundary

This phase makes the address contract representable and testable. It does not
provide the production bootstrap mapping validator, copy the IDT to physical
0x0021A000, execute LIDT in the boot path, unmask IRQ0, or claim QEMU timer
delivery. Those remain separate integration and runtime verification work.
