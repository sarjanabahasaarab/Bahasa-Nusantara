# Phase 733 — Validated x86-64 Ring-3 entry descriptor

## Implemented

Adds a freestanding helper that converts a successfully prepared native process image into a five-word IRETQ frame: RIP, CS, RFLAGS, RSP, SS. It requires a loaded process image, canonical lower-half user entry and stack addresses, and a 16-byte-aligned stack top. It selects the repository's Ring-3 code/data selectors and a conservative initial RFLAGS value (reserved bit 1 and IF only).

The initial RSP is stack_top - 8, matching the System V AMD64 function-entry alignment (RSP mod 16 == 8). The descriptor also identifies a zero-valued initial return slot. It deliberately leaves ready_for_iret false: the caller must populate that slot using a checked user-memory writer before any assembly transition.

## Security boundary

This module does not write user memory, activate CR3, update TSS.RSP0, configure syscall MSRs, or execute IRETQ. A descriptor is not proof that the user page tables are active or that the kernel entry stack is safe. No direct user-mode transition is exposed here.

## Validation

The Phase 733 test covers selector values, RFLAGS, entry/stack validation, System V stack alignment, and rejection of uninitialized/unloaded or noncanonical inputs. CI compiles the module freestanding and runs the host-side unit test.
