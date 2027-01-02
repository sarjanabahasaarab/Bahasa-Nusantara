# Phase 827 — Clear stale scheduler task ID output on failure

## Finding

`nusantara_os_scheduler_add()` only assigned the caller's task ID output
after successfully adding a task. Invalid arguments, an exhausted task table,
or exhausted task IDs could leave a stale ID from an earlier operation.

## Change

- Validate the output pointer first, then clear the pointed-to ID to zero.
- Preserve the existing validation and allocation behavior after clearing.
- Document the output contract in the public scheduler header.
- Add regression coverage for a null scheduler, an invalid stack pointer,
  and a full task table; each failure must leave the output ID at zero.

## Validation

The existing `.github/workflows/scheduler-phase99.yml` workflow compiles the
scheduler contract test with GCC using strict warnings and performs an
AArch64 freestanding compile. CI must complete successfully before this
phase is considered validated. No local test execution is claimed.

## Scope

This change does not alter task allocation, scheduling policy, task lifecycle,
CPU ownership, or architecture context switching.
