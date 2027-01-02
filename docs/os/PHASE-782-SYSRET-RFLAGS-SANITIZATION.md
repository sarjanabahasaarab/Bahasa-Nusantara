# Phase 782 — SYSRET user RFLAGS sanitization

## Finding

The SYSCALL entry mask (Phase 781) clears unsafe flags in the live kernel RFLAGS, but SYSCALL saves the original user RFLAGS in R11. The existing SYSRET return path masked only IOPL, NT and VM (0x37000), leaving AC and other policy-controlled flags available for restoration.

## Change

Before SYSRETQ, the return frame now clears TF, DF, IOPL, NT, RF, VM and AC with mask 0x00077500. IF is deliberately preserved so user-mode interrupts remain enabled according to the caller's saved state. Reserved bit 1 is then set. The regression checks the exact generated instruction bytes and ordering before SYSRETQ.

## Validation boundary

This is a structural bytecode regression. It does not replace QEMU execution of Ring 3 syscalls and interrupt behavior.
