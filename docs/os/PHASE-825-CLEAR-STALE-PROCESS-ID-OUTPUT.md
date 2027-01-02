# Phase 825 — Clear stale process ID output on create failure

## Finding

`nusantara_os_process_create()` wrote the output PID only on success. When
creation failed (for example, an invalid parent or address-space root), a
caller-provided PID variable retained its previous value. A caller that failed
to check the status could then mistake a stale PID for the result of the
failed create operation.

## Change

- Reject a null PID output pointer first.
- Clear the caller-owned PID output to zero before validating the remaining
  arguments or mutating the process manager.
- Keep PID allocation and successful process registration unchanged.
- Extend the Phase 100 regression test with a sentinel PID before invalid
  parent, invalid address-space, and invalid task cases; each failure must
  leave the output PID at zero.

## Validation

The existing Phase 100 workflow compiles the process manager and runs its
contract test. CI must complete before this change is considered validated.
No local test execution is claimed.

## Scope

This is an API failure-contract hardening change. It does not change process
lifecycle semantics, scheduler registration, address-space activation, or
Ring-3 launch behavior.
