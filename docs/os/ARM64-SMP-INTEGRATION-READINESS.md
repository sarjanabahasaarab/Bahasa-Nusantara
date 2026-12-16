# ARM64 SMP Integration Readiness

> **Status:** engineering execution contract; not an implementation claim or SMP certification.  
> **Prepared:** 4 December 2026  
> **Target:** ARM64 kernel integration on QEMU, followed by explicitly identified hardware validation.

## 1. Purpose

This document turns the currently tracked ARM64 SMP blockers into an ordered, evidence-driven integration sequence. It is deliberately complementary to the implementation work in PR #352 and the open acceptance issues #234 and #299–#301. It does not replace those tasks, prescribe speculative code changes, or claim that SMP is operational.

The project must distinguish:
- host-side unit tests and deterministic register/interrupt fakes;
- single-CPU or boot-only QEMU evidence;
- multi-CPU QEMU evidence with observable execution on each CPU;
- physical-device evidence for a named board and firmware configuration.

Passing one level does not imply passing the next.

## 2. Current tracked work and boundaries

| Work item | Scope already identified | What it does not prove |
|---|---|---|
| PR #352 — Phase 212 | Verify current PE identity against mailbox affinity before local IPI handler binding and SGI enable | Real MPIDR access on hardware, cross-PE SGI delivery, vector installation, global IRQ activation, or end-to-end SMP |
| Issue #234 | Define safe exception/syscall dispatch state and callback lifetime for multiple CPUs | That a per-CPU design or immutable publication is implemented |
| Issue #299 | Reclaim terminated tasks only after a real post-switch acknowledgement on a safe replacement/idle stack | That task lifecycle is SMP-safe |
| Issue #300 | Demonstrate ARM64 SMP boot and per-CPU scheduling under QEMU `-smp 2` | That merely discovering two CPUs means both execute scheduled work |
| Issue #301 | Deliver remote wakeups through target-CPU ownership, bounded queues, and safe rescheduling | That sender CPUs may mutate another CPU's run queue |

Do not duplicate the code or tests owned by these active work items. Update this document only when their actual merged state or evidence changes.

## 3. Required implementation order

### Gate A — Establish CPU-local identity and storage

1. Identify the authoritative logical CPU ID and the mapping to MPIDR Aff3:Aff0.
2. Verify that the current execution context reads its own MPIDR; never accept a caller-supplied CPU identity as proof.
3. Define initialization and publication rules for per-CPU storage, including secondary-CPU entry and failure cleanup.
4. Reject duplicate, out-of-range, or conflicting CPU mappings.
5. Keep host fakes clearly labelled as host tests.

**Evidence:** tests for matching/mismatching affinity, failed identity reads, duplicate mapping, and unavailable per-CPU storage. QEMU logs must identify the executing PE.

### Gate B — Make exception and syscall dispatch safe

1. Resolve Issue #234 before enabling concurrent exception/syscall dispatch.
2. Choose and document either immutable safely-published dispatch state or a genuinely per-CPU dispatch model.
3. Specify callback/context ownership and lifetime through shutdown and failed initialization.
4. Define whether registration is boot-only, one-shot, or dynamically replaceable; reject unsupported transitions.
5. Ensure an exception on CPU N cannot observe another CPU's transient or stale syscall context.

**Evidence:** initialization-twice and partial-failure tests, callback lifetime tests, and concurrent dispatch tests where the harness supports them. No claim of SMP safety from a single-threaded host test.

### Gate C — Prove safe task lifecycle transitions

1. Resolve Issue #299 independently of the remote-wakeup work.
2. Treat task-to-task and task-to-idle handoff as distinct paths.
3. Do not acknowledge a context switch before the architecture has actually returned to the replacement context.
4. Do not reclaim a stack or address space while it may still be active on any CPU.
5. Verify both task orderings so the last task is not hard-coded by test sequence.

**Evidence:** negative reap before acknowledgement, positive reap after a real safe handoff, both handoff paths, and repeatable QEMU regression traces.

### Gate D — Prove two-CPU boot and scheduler ownership

1. Resolve Issue #300: boot a documented ARM64 QEMU machine with `-smp 2`.
2. Record CPU0 and CPU1 online events and their distinct MPIDR identities.
3. Demonstrate a scheduled task executing on each CPU; CPU discovery alone is insufficient.
4. Assert that scheduler-local state is accessed only by its owner CPU.
5. Exercise secondary-CPU startup failure and orderly quiesce paths.

**Evidence:** preserved QEMU command line, machine/firmware configuration, serial log, per-CPU task trace, and CI job URL tied to the exact commit.

### Gate E — Prove remote wakeup end to end

1. Resolve Issue #301 after the CPU identity, dispatch, lifecycle, and two-CPU scheduler prerequisites are stable.
2. Keep the SGI handler bounded: receive/acknowledge notification and request owner-CPU work; do not context-switch directly in the handler.
3. Apply ACCEPT / RETRY / DISCARD only on the owner CPU with lifecycle validation.
4. Preserve RETRY requests; DISCARD only proven stale or terminal work.
5. Prove sender CPU never mutates the target CPU's run queue directly.

**Evidence:** trace enqueue → IPI delivery → dequeue/decision → READY → reschedule request → task execution on the target CPU. Cover queue-full, stale-head, transient-retry, shutdown, and quiesce cases.

## 4. Integration matrix

| Scenario | Host test | QEMU single CPU | QEMU `-smp 2` | Physical ARM64 |
|---|---:|---:|---:|---:|
| MPIDR-to-logical-ID mapping | Required | Required | Required | Required for board claim |
| Per-CPU storage and exception dispatch | Required | Required | Required | Required for board claim |
| Syscall context isolation | Required | Required | Required | Required for board claim |
| Task-to-task and task-to-idle reclamation | Required | Required | Required | Required for board claim |
| Per-CPU scheduler execution | Insufficient alone | Insufficient | Required | Required for hardware claim |
| Remote IPI wakeup and target execution | Insufficient alone | Insufficient | Required | Required for hardware claim |

For each result, record status as **PASS**, **FAIL**, or **NOT_VERIFIED**. Missing logs, skipped jobs, host-only substitutes, or tests run against a different commit must remain **NOT_VERIFIED**.

## 5. Safety and merge policy

- Work on isolated branches; do not push directly to `main`.
- Inspect open PRs and issue ownership before changing a subsystem.
- Keep each implementation change narrow and linked to its acceptance issue.
- Never weaken a test, hide a failing job, or relabel a mock as hardware evidence to obtain a green gate.
- Require CI on the exact PR head and review before merge.
- Do not enable SMP or global interrupt paths based only on successful host tests.
- Do not claim hardware support without naming the tested board, firmware, toolchain, and reproducible procedure.

## 6. Exit criteria

ARM64 SMP integration is not complete until Gates A–E have evidence at their required levels, all relevant tests pass on the same recorded revision, and limitations are documented. A successful Phase 212 local-IPI helper test is a prerequisite contribution, not completion of these gates.

## 7. Related work

- [PR #352 — Phase 212 MPIDR-verified local IPI activation](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/pull/352)
- [Issue #234 — per-CPU exception and syscall dispatch state](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/issues/234)
- [Issue #299 — task lifecycle acknowledgement](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/issues/299)
- [Issue #300 — ARM64 SMP boot and per-CPU scheduling](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/issues/300)
- [Issue #301 — end-to-end remote wakeup](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/issues/301)
