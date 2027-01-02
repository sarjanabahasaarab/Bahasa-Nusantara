# Phase 784 — Native exception dispatcher user-copy fixup integration

## Changes

The native x86-64 exception dispatcher now receives the per-CPU
`nus_x86_64_user_copy_fault_scope` through its operations structure. For a
Ring 0 page fault (vector 14), it reads CR2 and asks the Phase 783 matcher to
validate the exact faulting RIP, CR2 address, page-fault error code, and saved
CS privilege level.

When the matcher accepts the fault, the dispatcher updates the saved trap
frame RIP to the registered fixup address, ends the scope, and returns
`NUS_X86_64_EXCEPTION_HANDLED`. The existing ISR common epilogue then restores
registers and executes IRETQ at the fixup address.

All nonmatching kernel exceptions retain the existing fatal path. User-origin
exceptions retain the process exception callback path.

## Regression

The Phase 702 dispatcher fixture now initializes a user-copy scope and verifies
that a matching kernel #PF resumes at the exact fixup RIP. It also verifies
that ordinary kernel exceptions remain fatal and Ring 3 exceptions retain
their process-termination path.

Run:
`sh pengujian/os/uji_x86_64_native_exception_dispatcher_fase702.sh`

## Integration boundary

This connects the matcher to the native C exception-dispatch path and trap-frame
RIP update. It does not yet provide the assembly copy primitive's fault/fixup
instruction labels, nor prove the complete ISR/IDT/bridge path is installed by
the boot sequence. Hardware recovery remains unproven until those pieces are
linked, activated, and tested under QEMU with a deliberately faulting user
buffer copy.
