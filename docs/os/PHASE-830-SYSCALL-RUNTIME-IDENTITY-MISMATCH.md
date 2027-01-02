# Phase 830 — Syscall runtime identity mismatch regression

## Finding

The Phase 711 runtime bridge validates the CPU-local task and process IDs
against the scheduler's current task and the process manager's resolved
identity. A mismatch returns `CONTEXT_MISMATCH` before dispatch and does not
publish a normal syscall return frame. The test suite did not directly cover
these two identity mismatch branches.

## Change

- Add a CPU-local process ID mismatch case.
- Add a CPU-local scheduler task ID mismatch case.
- Assert both return `NUS_X86_64_SYSCALL_RUNTIME_CONTEXT_MISMATCH`.
- Assert CPU-local state remains `IN_SYSCALL` and no return value is
  published.

## Validation

The existing Phase 711 shell test and workflow compile and run the native
syscall dispatcher/bridge contract. CI must pass before this phase is
considered validated. No local test execution is claimed.

## Scope

Test-only change. It does not modify syscall dispatch, CPU-local transitions,
hardware SYSCALL entry/exit, CR3, or Ring-3 activation.
