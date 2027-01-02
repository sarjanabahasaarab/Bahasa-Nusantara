# Phase 813 — Fail-closed syscall process-context resolution

## Ringkasan

`nus_x86_64_resolve_syscall_process_context()` now clears its output structure before validating the scheduler task and resolving the process/address-space identity.

Previously, a failed lookup left the caller's previous `process_id`, `scheduler_task_id`, `pml4_physical`, and `process_kind` untouched. A caller that mishandled a non-OK status could therefore observe stale identity/address-space data from an earlier successful lookup.

## Contract

- A null output pointer returns `NUS_X86_64_SYSCALL_CONTEXT_INVALID_ARGUMENT`.
- For every non-null output pointer, the output is zeroed before any other validation.
- On success, the resolver fills the output with the unique running process matching the current running scheduler task.
- On any failure, output remains zeroed.
- Callers must still check the returned status; zeroing is defense in depth, not a replacement for status handling.
- This helper remains read-only and does not switch CR3, acquire locks, or retain object lifetimes.

## Regression coverage

The Phase 710 test now seeds the output with a fake prior process identity and page-table root before invalid current-task input, a task that is not the current running task, and an invalid process page-table root. Each failure must return the expected status and leave all output fields zero.

## Validation boundary

The change is statically reviewed against the current source and regression test. No executable test or ISO build is claimed here; CI must provide that evidence.
