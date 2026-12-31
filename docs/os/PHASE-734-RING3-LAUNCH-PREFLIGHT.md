# Phase 734 — Ring-3 launch preflight contract

## Purpose

Adds a fail-closed preflight that composes the Phase 732 process image, Phase 733 user IRETQ descriptor, PMM-backed higher-half kernel stack, and installed native GDT/TSS state.

## Checks

- ELF and user stack share one PML4; the kernel stack uses that same address space.
- The user frame is marked ready and its selectors, RFLAGS, RIP, and return-slot relationship match the process image.
- Every kernel-stack frame is allocated and mapped, the stack range is non-empty and aligned, and its computed top matches TSS.RSP0.
- GDT/TSS is initialized and installed and the TSS descriptor address is aligned.

## Explicit non-goals

This is a preflight contract, not a context switch. It does not write CR3, change TSS.RSP0, alter scheduler ownership, change interrupt state, or execute IRETQ. A later architecture-specific handoff must still prove the active CR3, CPU-local kernel stack, interrupt/preemption discipline, and safe return path before user execution.

## Validation

A host-side test covers a valid composed launch packet and each major mismatch/not-ready failure. CI compiles the helper freestanding and runs the test.
