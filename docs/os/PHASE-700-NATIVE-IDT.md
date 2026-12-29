# Phase 700 — Native x86-64 IDT

Implements the 256-entry, 16-byte x86-64 IDT gate table (4096 bytes), gate
encoding for interrupt and trap gates, selector validation against kernel CS
0x08, DPL validation, IST index validation, and a platform LIDT callback.

The table address supplied at initialization must be the actual stable,
16-byte-aligned higher-half virtual address of the gate array. The platform
callback must execute LIDT at CPL0. Handler addresses must point to executable,
mapped kernel text. The component does not synthesize ISR assembly stubs,
normalize hardware exception error-code frames, or install exception/IRQ
handlers. Those are separate integration tasks.

Validation: sh pengujian/os/uji_x86_64_native_idt_fase700.sh.

This phase does not claim hardware interrupt delivery or a bootable kernel
interrupt path until privileged LIDT, ISR stubs, dispatch, PIC/APIC routing,
and QEMU tests are connected.
