# Phase 705 — Native Init Service Supervisor

Phase 705 adds a freestanding-friendly, fixed-capacity service supervisor core
for the future /init userland process.

## Included

- Bounded service registry with validated names and absolute executable paths.
- Dependency-aware startup with cycle detection.
- Required and optional services.
- Process launch, poll, termination, and monotonic clock supplied by the native
  kernel/userland platform adapter.
- Restart policies: never, on failure, and always; bounded restart count and
  saturating exponential backoff.
- Reverse registration-order shutdown, intended to match dependency order.
- Structured log callback; no host shell or dynamic allocation is used.

## Default service composition contract

The platform /init entry point should register and start, in order:
1. pencatatan (logging)
2. perangkat (device manager; depends on logging)
3. penyimpanan (VFS/root filesystem; depends on device manager)
4. akun (identity/session; depends on logging and storage)
5. grafis (display/compositor; depends on device manager and storage)
6. masukan (input; depends on device manager)
7. desktop (desktop shell/session; depends on accounts, graphics, input)

The service supervisor does not fabricate executable files or kernel syscalls.
The platform must provide a real spawn/poll/terminate/clock adapter and
service binaries. Missing required services must fail startup closed.

## Important boundary

This phase is the service-manager core, not a bootable /init executable.
A real /init must be linked against the NUSANTARA syscall ABI, ELF loader,
process creation, IPC, VFS, and rootfs. Those interfaces must be verified
before wiring the executable. It does not claim a production init process,
successful native boot-to-desktop, or persistent root filesystem.

## Validation

Run:
sh pengujian/os/uji_native_init_service_supervisor_fase705.sh

The host test uses an explicit fake platform adapter to verify dependency
ordering, restart backoff, shutdown, duplicate/invalid dependency handling,
and service lookup. This is host unit coverage, not a kernel/QEMU test.
