# Phase 786 — Paged user-copy assembly adapter

Phase 786 provides callback adapters so the existing `nus_x86_64_paged_user_copy_ops`
can use the Phase 785 scoped x86-64 assembly routines without changing the
existing paged-copy API or breaking existing test fixtures.

## Wiring

Create one adapter per logical CPU and initialize it with that CPU's Phase 783
fault scope plus the address-space acquire/release callbacks. Then assign:

- `ops.context = &adapter`
- `ops.acquire_address_space = nus_x86_64_paged_user_copy_asm_acquire`
- `ops.release_address_space = nus_x86_64_paged_user_copy_asm_release`
- `ops.copy_from_user_fault_safe = nus_x86_64_paged_user_copy_asm_from_user`
- `ops.copy_to_user_fault_safe = nus_x86_64_paged_user_copy_asm_to_user`

The page-table validation callbacks and PML4 metadata remain supplied by the
caller's existing paged-copy configuration.

## Concurrency contract

The adapter does not itself pin a thread to a CPU or implement a scheduler
lock. The acquire callback must serialize address-space lifetime and ensure
the current task cannot migrate while the copy is in progress. The dispatcher
must be configured with the same per-CPU scope. These are mandatory platform
responsibilities.

## Validation

Run `sh pengujian/os/uji_native_paged_user_copy_asm_adapter_fase786.sh`.
The fixture validates adapter construction, callback forwarding, zero-length
copy semantics, and acquire failure. It does not induce a real page fault.
