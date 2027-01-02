# Phase 772 — Link syscall CPU-local and Ring-3 binding ABI

## Finding

The repository already contains bounded per-CPU syscall state (`native-syscall-cpu-local`), a stable GS CPU-local prefix (`native-syscall-gs-cpu-local-abi`), and a read-only Ring-3 CPU binding preflight (`ring3-cpu-binding`). Their hosted/freestanding regression coverage existed, but the native kernel payload build did not compile or link these modules.

## Change

The native build now compiles and links all three modules and verifies their exported initialization, validation, and binding symbols with `llvm-readelf`. The build manifest records each linked module.

## Runtime boundary

This phase only links existing state/ABI modules. It does not write IA32_GS_BASE, configure syscall MSRs, install a new LSTAR entry, perform scheduler handoff, or claim that the native payload executes the syscall path. Existing bootstrap syscall behavior remains a separate implementation.

## Validation

The PR must pass the native build, symbol checks, Phase 735 CPU binding regression, and QEMU/ISO validation.
