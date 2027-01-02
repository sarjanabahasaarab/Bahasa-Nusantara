# Phase 779 — Reject user AC flag in syscall capture

## Finding

Phase 778 rejected IOPL, NT, RF and VM in the captured user RFLAGS. A further review of x86-64 memory protection found that AC (bit 18) also needs an explicit policy: with SMAP enabled, AC participates in the supervisor access override mechanism. The native syscall capture contract must not accept a user state that claims AC is set.

## Change

The forbidden RFLAGS mask now includes bit 18 (AC), in addition to IOPL, NT, RF and VM. The Phase 711 regression adds an AC-set case and keeps the normal 0x202 user flags case valid.

## Boundary

This is state validation, not hardware SMAP activation. The hardware SYSCALL entry must still configure IA32_FMASK to clear AC before kernel execution and the kernel must use STAC/CLAC only around narrowly-scoped user-copy operations if SMAP is enabled.
