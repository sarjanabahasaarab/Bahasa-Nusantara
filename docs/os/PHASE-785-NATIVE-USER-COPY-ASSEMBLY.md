# Phase 785 — Native x86-64 user-copy assembly primitives

## Implementation

Adds two SysV AMD64 assembly routines:

- `nus_x86_64_copy_bytes_from_user_asm`: copies from a user source to a kernel destination.
- `nus_x86_64_copy_bytes_to_user_asm`: copies from a kernel source to a user destination.

Each routine has a globally named `rep movsb` fault instruction and a fixup label. The C wrappers register those exact instruction addresses and the user-buffer interval with the per-CPU Phase 783 scope before entering assembly. On ordinary completion they end the scope. If the exception dispatcher redirects RIP to the fixup, the dispatcher ends the scope and assembly returns an error.

## Safety contract

- Caller pins execution to the CPU owning the scope and prevents migration/preemption.
- Caller keeps the address space stable across the transfer.
- The matching exception dispatcher must be active and configured with the same scope.
- This does not replace page-table range validation performed by the Phase 709 paged-copy layer.
- Partial copies are possible on fault; callers must treat nonzero status as incomplete and must not assume rollback.

## Validation

`sh pengujian/os/uji_native_user_copy_asm_fase785.sh` compiles the C wrapper and assembly for freestanding x86-64 and checks all six exported routine/fault/fixup symbols.

## Boundary

Symbol/compile validation is not a hardware fault-recovery proof. The kernel exception bridge must be installed and exercised in QEMU with a deliberately faulting buffer before this path is considered active.
