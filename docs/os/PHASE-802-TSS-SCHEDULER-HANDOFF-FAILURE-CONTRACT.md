# Phase 802 — TSS scheduler handoff failure contract

## Scope

The x86-64 scheduler handoff selects a runnable task, resolves its kernel stack top, updates the current CPU's TSS.RSP0, and only then switches context.

## Failure semantics

- The scheduler may already have advanced its selection state when a later validation or TSS update fails.
- A resolver failure means no RSP0 update callback is invoked by the handoff.
- A nonzero TSS update callback result does not prove that the callback had no side effects. The TSS implementation may have partially changed software or hardware state before reporting failure.
- Therefore, callers must treat `NUS_X86_64_TSS_HANDOFF_TSS_UPDATE_FAILED` as fatal for the current CPU. They must not continue executing as though the previous RSP0 were guaranteed, and must not retry the handoff without a separately established recovery protocol.
- `selected_task_id` is written only after the RSP0 callback reports success. It is not a recovery indicator and remains unchanged on callback failure.

## Ownership and serialization

The caller must serialize scheduler operations and ensure the handoff runs on the active task's kernel stack. The stack resolver remains responsible for proving that the returned canonical, 16-byte-aligned upper-half stack is mapped and writable. This API independently checks canonicality and alignment, but does not inspect page tables.

## Regression coverage

The Phase 743 contract test now verifies that a failing RSP0 callback does not publish a new task ID or report a successful callback count. This is a contract test for caller-visible state; it does not emulate partial hardware TSS writes.

## Validation status

Run `pengujian/os/uji_native_tss_scheduler_handoff_fase743.sh` and the repository CI workflows. No test result is claimed until those runs complete.
