# Phase 705 — Native Init Service Supervisor

Phase 705 adds a freestanding-friendly, fixed-capacity supervisor core and a
default service graph for the future /init userland process.

## Default service graph

1. pencatatan — logging
2. perangkat — device manager; requires logging
3. penyimpanan — VFS/root filesystem; requires device manager
4. akun — identity/session; requires logging and storage
5. grafis — display/compositor; optional until a supported framebuffer exists
6. masukan — input; optional until a supported input driver exists
7. desktop — graphical shell/session; optional and depends on account, graphics,
   and input services
8. shell — NUSANTARA command shell; optional and depends on storage and account

## Supervisor behavior

- Bounded service registry with validated names and absolute executable paths.
- Dependency-aware startup with cycle detection and fail-closed required services.
- Process launch, poll, termination, and monotonic clock supplied by the native
  kernel/userland platform adapter.
- Restart policies: never, on failure, and always; bounded restart count and
  exponential backoff.
- Reverse registration-order shutdown.
- Structured log callback; no host shell or dynamic allocation is used.

## Important boundary

This is the init/service-supervisor core and service manifest, not a bootable
/init executable. The platform must supply a real spawn/poll/terminate/clock
adapter, syscall ABI, ELF loader, IPC, VFS/rootfs, and the listed service
binaries. Missing required services fail startup closed. This phase does not
claim production init, native boot-to-desktop, or persistent root filesystem.

## Validation

Run:
sh pengujian/os/uji_native_init_service_supervisor_fase705.sh

The host test uses a fake platform adapter; it is unit coverage, not a
kernel/QEMU boot test.
