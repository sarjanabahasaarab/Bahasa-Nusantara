# Phase 824 — Clear stale Ring-3 entry context on preparation failure

## Finding

Both `nus_x86_64_user_entry_prepare()` and
`nus_x86_64_user_entry_prepare_sysv()` returned failure without clearing
their output context. If a caller reused a context that previously held a
valid user frame, a failed preparation could leave stale RIP/RSP/selectors and
a stale ready flag visible to later code.

Callers must still check the return status, but clearing output on failure
makes the API fail-closed and prevents accidental reuse of a previously valid
frame.

## Change

- Clear the output context immediately after validating that the output pointer
  itself is non-null.
- Keep the existing validation and successful frame construction unchanged.
- Add regression coverage for invalid legacy and System V preparation using a
  deliberately poisoned output context.
- Assert that every output field is zero after each failed preparation.

## Validation

The Phase 729 workflow already includes the Phase 733 test script and compiles
`native-user-entry.c` with freestanding warnings-as-errors flags. The PR must
complete that workflow before this change is considered validated. No local
execution is claimed here.

## Scope

This change does not activate CR3, TSS, GS base, scheduler ownership, or IRETQ.
It hardens the preparation API only.
