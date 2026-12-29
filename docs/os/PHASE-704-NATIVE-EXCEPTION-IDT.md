# Phase 704 — Native Exception IDT Wiring

Phase 704 adds a bounded, preflighted helper that configures IDT vectors 0–31
from a caller-provided handler-address table and explicit per-vector IST map.

## Gate policy

- All gates use the kernel code selector 0x08.
- Vectors 3 (#BP) and 4 (#OF) are trap gates with DPL 3.
- All other exception vectors are interrupt gates with DPL 0.
- IST indices are supplied explicitly by the platform. The helper does not
  invent stack assignments or claim that the corresponding TSS IST stacks exist.
- Every handler address and IST index is validated before any gate is changed.
- Configuration is refused after the IDT has been installed.

## Integration contract

The handler table must contain stable, mapped, executable higher-half addresses
for the Phase 701 ISR stubs. The IDT object's gate array must reside at the
same mapped address passed to Phase 700's IDT initializer. The platform must
configure and validate matching TSS IST stacks before executing LIDT.

This phase populates the gate table; it does not install GDT/TSS, set GS base,
provide the CPU-local Phase 702 dispatcher bridge, or prove hardware exception
delivery. Kernel-fatal handling must remain fail-closed and must never return
to the ISR's IRETQ path.

## Validation

Run:

```sh
sh pengujian/os/uji_x86_64_native_exception_idt_fase704.sh
```

The test checks gate encoding, selector, DPL, IST selection, preflight
atomicity for invalid inputs, and the install boundary.
