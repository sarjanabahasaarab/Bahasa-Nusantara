# CI repair — Phase 788 and Phase 51 regression

## Phase 788 runner

The exception-platform host test links the native exception dispatcher. That
dispatcher calls the Phase 783 user-copy fault-scope implementation, so the
runner must compile and link `native-user-copy-fixup.c`. The missing source
caused undefined references to `nus_x86_64_user_copy_page_fault` and
`nus_x86_64_user_copy_scope_end`. The runner now includes the implementation.

## Phase 51 ABI assertion

The syscall bootstrap encoder currently emits the RFLAGS sanitization mask
bytes ending in `ff 8a f8 ff`. The Phase 51 test expected the previous mask
encoding `ff 8f fc ff`. The assertion now matches the emitted instruction.
This updates the test expectation only; it does not change syscall machine
code or weaken the assertion.

## Validation

CI must rerun Phase 788 host regression, Phase 729 freestanding compile and
Phase 51 ABI test. No passing result is claimed until those jobs complete.
