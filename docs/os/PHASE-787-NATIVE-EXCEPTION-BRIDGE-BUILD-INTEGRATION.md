# Phase 787 — Native exception bridge build integration

## Changes

The freestanding native kernel build now compiles and links the existing x86-64
exception bridge, exception IDT configurator, and ISR entry stubs alongside the
native exception dispatcher.

The final native ELF symbol contract now requires:

- `nus_x86_64_exception_dispatch`
- `nus_x86_64_exception_bridge_install`
- `nus_x86_64_native_exception_idt_configure`
- `nus_x86_64_exception_stub_table`
- `nus_x86_64_isr_common`

This prevents the build from silently omitting the bridge or assembly entry
layer while still producing a kernel ELF.

## Regression

CI runs the existing Phase 701 ISR assembly test, Phase 704 exception-IDT
configuration test, and Phase 706 bridge test.

## Activation boundary

This phase proves build/link presence and preserves the existing test contracts.
It does not install the GDT/TSS, populate the live IDT, publish a per-CPU
dispatcher, or execute LIDT in the boot path. The platform must still supply
valid mapped ISR addresses, TSS.RSP0/IST stacks, a per-CPU resolver, and invoke
bridge installation before enabling exception delivery. QEMU delivery remains
a separate required proof.
