# Phase 831 — CPU-local syscall begin failure atomicity

## Finding

The CPU-local syscall state machine rejects invalid task/process identities,
invalid user flags, and generation exhaustion before transitioning from IDLE.
The existing tests checked status codes but did not prove that every field
remained unchanged on those rejected begin operations.

## Change

- Snapshot the initialized CPU-local object before invalid begin attempts.
- Test zero task ID, zero process ID, and forbidden RFLAGS IOPL bits.
- Assert byte-for-byte state preservation after each rejection.
- Assert generation exhaustion also leaves the entire CPU-local object
  unchanged.

## Validation

The existing Phase 713 shell test compiles with C11, strict warnings, and
executes the CPU-local state-machine regression. CI must pass before this
phase is considered validated. No local test execution is claimed.

## Scope

Test-only change. No production CPU-local semantics or hardware entry/return
code is changed.
