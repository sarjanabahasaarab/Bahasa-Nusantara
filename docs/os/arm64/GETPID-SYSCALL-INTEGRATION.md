# ARM64 GETPID syscall integration

## Contract

The ARM64 syscall ABI reserves syscall number `4` for `GETPID`. The generic
syscall dispatcher invokes the optional `getpid` operation in the
`nusantara_arm64_user_syscall_ops_t` service. The callback receives only its
trusted kernel context; it does not receive or trust a PID supplied in EL0
registers.

The process syscall adapter installs this callback using
`nusantara_arm64_process_scheduler_current_process_id()`. The scheduler
validates that the caller is the owner CPU's currently RUNNING task, that the
task has a live process binding, and that the process identifier is nonzero.
Failure is returned as `-EFAULT` (`NUSANTARA_ARM64_SYSCALL_EFAULT`).

## Per-CPU dispatch

The adapter only prepares callbacks in the caller's ops structure. It does
not call `nusantara_arm64_exception_set_handler()` and does not replace the
architectural exception router.

For SMP use, prepare one syscall service for the intended CPU/process domain
with `nusantara_arm64_user_syscall_service_prepare()`, then pass
`nusantara_arm64_user_syscall_service_handle` and that service context to the
CPU-local exception router. The router remains the owner of IRQ and SVC
dispatch. Service objects and adapter contexts must remain immutable and
alive until that CPU can no longer dispatch through them.

The legacy single-core `nusantara_arm64_user_syscall_init()` API remains a
compatibility path that installs a global handler; it is not the recommended
integration path for per-CPU/SMP operation.

## Scope and limitations

- `GETPID` returns a scheduler-backed process identity for the current
  RUNNING process.
- `WRITE` remains the existing pointer-and-length output callback. It does
  not yet implement file descriptors, path lookup, VFS permissions, or
  filesystem capability enforcement.
- Native filesystem capability enforcement remains a separate milestone and
  must not be inferred from this syscall.
- The host contract test verifies process A, process B after yield, and process
  A after the peer exits. QEMU proof is only established when the relevant
  workflow completes successfully.
