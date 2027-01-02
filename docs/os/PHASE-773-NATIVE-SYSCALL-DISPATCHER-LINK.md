# Phase 773 — Native syscall dispatcher link integration

## Finding

The repository already has a bounded native syscall dispatcher for `PROCESS_ID`, `CONSOLE_WRITE`, and `PROCESS_EXIT`, including scheduler/process identity resolution and paged user-copy validation. It was covered by the Phase 711 regression test but was not linked into the native kernel payload.

## Change

The native build now compiles and links the process and scheduler C runtime, syscall process-context resolver, user page-table range validator, paged user-copy adapter, and syscall dispatcher. Representative public symbols are checked in the linked ELF. Include paths for process, scheduler, and x86-64 native headers are explicit.

## Safety boundary

This integrates the dispatcher as linked code only. It does not claim that the SYSCALL entry stub calls this dispatcher, nor that the process-exit callback performs a non-returning scheduler handoff. Those require separate runtime wiring and QEMU evidence.

## Validation

The PR must pass freestanding compilation, the Phase 711 native syscall dispatcher regression, native kernel symbol checks, QEMU boot, and PC ISO validation.
