# Phase 757 — Freestanding native IDT memory operations

## CI finding

The native kernel build targets `x86_64-unknown-none-elf` without a hosted
libc sysroot. `native-idt.c` included `string.h` for only `memset` and
`memcpy`, causing freestanding compilation to fail with missing libc headers.

## Fix

- Remove the hosted `string.h` dependency from the native IDT implementation.
- Add small bounded byte-loop helpers for zeroing the 256-entry IDT gate array
  and copying the caller-provided existing gate array.
- Keep the operations limited to the fixed compile-time IDT array size.
- Preserve public IDT API and descriptor layout.

## Validation

The existing freestanding build compiles native-idt.c with no hosted libc
headers. The CI pipeline is expected to rerun all native build and regression
checks. This change does not claim runtime timer activation or QEMU IRQ0
delivery.
