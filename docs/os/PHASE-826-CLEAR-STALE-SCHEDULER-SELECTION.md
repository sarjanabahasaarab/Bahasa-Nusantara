# Phase 826 — Clear stale scheduler selection output on failure

## Finding

The native scheduler dispatch and TSS scheduler handoff APIs wrote
`selected_task_id` only on success. If no runnable task existed, stack
resolution failed, or the TSS update callback failed, a caller-owned output
could retain a previous task ID.

## Change

- Require a non-null output pointer, then clear it to zero before other
  validation and scheduler operations.
- Apply the same fail-closed output contract to the regular scheduler dispatch
  and the TSS-aware handoff.
- Extend the scheduler dispatch regression to cover an empty scheduler.
- Extend the TSS handoff regression to cover no runnable task, invalid stack
  resolution, and failed RSP0 installation.

## Validation

The existing Phase 741 and Phase 743 workflows exercise these components.
Their CI results must complete before this change is considered validated.
No local test execution is claimed.

## Scope

This change does not alter task selection policy, switch address spaces, or
activate Ring-3 execution. It only makes caller-visible output deterministic
on failure.
