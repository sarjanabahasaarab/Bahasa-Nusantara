# Phase 701 — Native x86-64 ISR Stubs and Normalized Exception Frame

Phase 701 adds native assembly entry points for architectural exception vectors
0–31. Every entry presents the dispatcher with the same prefix:
15 saved general-purpose registers, vector, error code, then the CPU exception
frame. Vectors whose architecture supplies an error code do not synthesize a
second one; all other vectors synthesize zero.

The exported `nus_x86_64_exception_stub_table` contains 32 handler addresses
in vector order. The platform must install those addresses into the native IDT
and provide `nus_x86_64_exception_dispatch()`. The common entry preserves
registers, aligns the stack for the System V AMD64 call boundary, and returns
with IRETQ after the dispatcher returns.

## Important integration constraints

- The dispatcher runs at CPL0 on the stack selected by the CPU/TSS. The frame's
  `rsp` and `ss` fields are valid only for a privilege-level transition.
- The dispatcher must not assume that all exceptions are recoverable. A kernel
  fault should follow the kernel-fatal policy; a user fault can be isolated by
  the process manager when its frame and address-space state are valid.
- IST selection is configured in IDT gates, not in these stubs.
- The platform must provide a valid TSS.RSP0, mapped executable stub text,
  mapped writable kernel/IST stacks, and a stable IDT table before enabling
  exceptions.
- This phase does not install IDT gates, implement the dispatcher, configure
  PIC/APIC, or claim that QEMU delivered an interrupt.

## Validation

Run:

```sh
sh pengujian/os/uji_x86_64_native_isr_fase701.sh
```

The test assembles the real source and checks that all 32 entry symbols, the
common entry, and the vector table are present. Hardware execution and complete
kernel integration remain separate validation gates.
