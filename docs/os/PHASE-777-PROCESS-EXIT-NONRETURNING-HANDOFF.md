# Phase 777 — Prevent return after process-exit handoff

## Finding

The syscall dispatcher invokes the platform process-exit callback. If that callback returns success, the old implementation returned a generic platform error. The CPU-local bridge then published that error as a normal `RETURN_READY` syscall result. That could permit a hardware entry path to return to a task whose exit callback claimed to have completed.

## Change

A distinct `NUS_X86_64_SYSCALL_DISPATCH_EXIT_HANDOFF_RETURNED` status now represents the violated non-returning callback contract. The CPU-local bridge maps it to `NUS_X86_64_SYSCALL_RUNTIME_EXIT_HANDOFF_RETURNED` and deliberately does not call `cpu_local_finish()`. The CPU-local state remains `IN_SYSCALL`; no normal user return value is published.

## Required caller behavior

This status is a fatal handoff-contract violation. The eventual assembly entry must not execute SYSRET/IRETQ on this path. A platform callback must either complete a non-returning scheduler handoff or never report success. The current hardware entry remains separate and is not activated by this change.

## Tests

The Phase 711 regression now runs PROCESS_EXIT through the CPU-local bridge, asserts the special status, and verifies the state remains `IN_SYSCALL` rather than `RETURN_READY`.
