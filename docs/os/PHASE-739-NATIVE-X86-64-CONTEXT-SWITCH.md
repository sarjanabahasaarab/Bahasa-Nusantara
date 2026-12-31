# Phase 739 — Native x86-64 cooperative kernel context switch

## Implemented

Adds a System V AMD64 assembly primitive that saves and restores RSP, RBX,
RBP, and R12–R15. A destination context resumes through the return address at
its saved RSP. A new kernel thread can be seeded with an aligned stack and an
entry trampoline. The test creates a separate worker stack and verifies two
round trips between worker and caller.

## Safety contract

- Context objects and stacks must remain allocated and pinned while runnable.
- Caller must serialize scheduler access and prevent migration/preemption races.
- This is cooperative switching only; timer preemption and trap entry are not
  implemented here.
- This routine does not change CR3, TSS.RSP0, GS_BASE, interrupt flags, or
  scheduler ownership.
- FPU/SIMD extended state is not saved. A kernel ABI policy or XSAVE support
  is required before allowing live extended state across a switch.
- This is not a Ring-3 IRETQ path and does not launch initramfs /init.

## Validation

A host-side x86-64 test creates an independent worker stack and checks that
execution suspends and resumes at the expected points. CI also compiles the
assembly object for the freestanding x86-64 target.
