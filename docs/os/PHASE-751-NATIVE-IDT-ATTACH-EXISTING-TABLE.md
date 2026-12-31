# Phase 751 — Attach to an existing native IDT

## Implementasi

- Adds `nus_x86_64_native_idt_attach` to initialize caller-owned IDT metadata
  while copying an already populated 256-entry gate table.
- Existing exception gates and IST assignments are preserved.
- Allows the timer platform coordinator to add vector 32 without clearing
  bootstrap-installed exception handlers.
- Retains the existing install callback contract so the platform can copy the
  updated table to its stable backing memory and execute LIDT.

## Contract

The caller must supply a readable 4096-byte existing gate table and a valid,
aligned, canonical kernel IDT address. The load callback must copy the updated
gate array to that backing address before executing LIDT. It must be called
with local interrupts disabled and with all descriptor handler addresses valid.

This phase does not change the active IDT, install the timer, or enable IRQ0
by itself. It only makes safe attachment possible and tests gate preservation.
