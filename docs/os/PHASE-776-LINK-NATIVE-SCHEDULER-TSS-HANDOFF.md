# Phase 776 — Link native scheduler and TSS handoff

## Finding

The native scheduler context dispatcher, TSS.RSP0-aware handoff, and x86-64 cooperative context-switch assembly already have focused regression tests (Phases 739, 741, and 743). They were not compiled or linked by the primary `scripts/build-kernel-native.ts` payload pipeline.

## Change

The native payload build now compiles and links:
- `native-scheduler-dispatch.c`
- `native-tss-scheduler-handoff.c`
- `native-context-switch.S`

The final ELF symbol audit checks the dispatcher, TSS handoff, and assembly context-switch symbols. The build manifest records the modules as linked and explicitly records that scheduler handoff is not activated by the bootstrap.

## Runtime boundary

This is a build/link integration only. It does not install a live per-CPU TSS, resolve real task kernel stacks, enter the scheduler safe point, or switch away from the bootstrap task at runtime. Those callbacks and scheduler ownership must be wired and exercised separately under QEMU before claiming task scheduling is active.

## Validation

The existing focused workflow already runs the Phase 739, 741, and 743 regressions. Native kernel build, symbol audit, QEMU boot, and ISO validation must complete before this PR is considered validated.
