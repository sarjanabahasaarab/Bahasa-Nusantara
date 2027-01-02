# Phase 829 — Syscall process-context failure matrix

## Finding

The Phase 710 resolver already clears its output structure before validation.
Its regression test covered null task, a task not currently registered, blocked
process, invalid address-space root, and ambiguous task ownership. The failure
matrix did not explicitly assert cleared output for null manager, null
scheduler, detached task identity, or a valid running task with no process
record.

## Change

- Add null manager and null scheduler cases.
- Add a detached task identity case that is not the scheduler's registered
  current task.
- Add an empty process-manager case that returns PROCESS_NOT_FOUND.
- Seed all output fields with sentinel values before each failure and assert
  every field is cleared.

## Validation

The existing Phase 710 shell test compiles the process manager, scheduler,
resolver, and regression test with the host C compiler. Its workflow must pass
before this phase is considered validated. No local test execution is claimed.

## Scope

Test-only change. It does not change resolver semantics, scheduler behavior,
process lifecycle, CR3, or Ring-3 activation.
