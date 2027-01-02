# Phase 778 — Validate user RFLAGS at syscall capture

## Finding

The CPU-local syscall capture validated that user RIP and RSP were in the lower user address range, but accepted any 64-bit RFLAGS value. The bootstrap SYSRET path separately clears IOPL, NT, RF and VM bits, but the native CPU-local capture contract did not enforce the same privileged/reserved policy.

## Change

The native capture now requires architectural RFLAGS bit 1 to be set and rejects IOPL (bits 12–13), NT (bit 14), RF (bit 16), and VM (bit 17) using a named mask. Other user-visible flags are preserved for the later architecture return-frame policy. The regression covers a missing reserved bit and privileged IOPL bits.

## Boundary

This validates captured state; it does not replace the hardware entry's final return-frame sanitization. The current bootstrap hardware syscall entry remains separate from the C CPU-local bridge.
