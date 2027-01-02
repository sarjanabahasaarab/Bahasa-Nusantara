# Phase 783 — Native user-copy page-fault fixup scope

## Purpose

Phase 707/709 define fault-safe user-copy callbacks but intentionally leave their hardware fault recovery to the platform. This phase adds a bounded per-CPU scope matcher that a future native #PF entry can consult.

## Contract

- Initialize the per-CPU scope with `nus_x86_64_user_copy_scope_init()` before first use.
- Only one active scope per CPU; caller must prevent migration/preemption while active.
- Match the exact faulting kernel instruction pointer.
- Match the faulting address to the registered user buffer interval.
- Reject user-origin faults, reserved-bit faults, and instruction-fetch faults.
- Enforce read/write direction against the page-fault error code.
- Return a registered kernel fixup instruction pointer; the caller must write it into the saved exception frame.
- Caller explicitly ends the scope after success or after applying fixup.

## Validation

Run `pengujian/os/uji_native_user_copy_fixup_fase783.sh`.

## Boundary

This phase does not patch the bootstrap #PF assembly handler or provide the copy primitive's fault/fixup labels. The matcher is not hardware-active until those pieces are connected and QEMU-tested. It must not be described as production fault recovery yet.
