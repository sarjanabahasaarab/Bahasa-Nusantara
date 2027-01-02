# Phase 828 — Process creation capacity failure contract

## Finding

Phase 825 established that a failed process creation clears the caller's PID
output. The existing tests covered invalid parent, address-space, and task
arguments, but did not exercise the two capacity-exhaustion paths.

## Change

- Fill the process table to its declared maximum and verify the next create
  returns `NUSANTARA_OS_PROCESS_FULL` with PID output cleared.
- Set the manager's next PID to `UINT64_MAX`, create the final representable
  PID, and verify the following create fails closed after the counter wraps
  to the reserved zero value.
- Keep production process allocation and lifecycle behavior unchanged.

## Validation

The existing `.github/workflows/process-userspace-phase100.yml` workflow
runs the Phase 100 host contract test with GCC strict warnings and compiles
the process manager for freestanding AArch64. CI must pass before this phase
is considered validated. No local test execution is claimed.

## Scope

This is regression coverage for capacity and identifier exhaustion. It does
not add process reclamation, scheduler integration, page-table activation,
or Ring-3 launch.
