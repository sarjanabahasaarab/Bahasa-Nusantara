# Phase 683 — Guarded VirtIO Block device activation

## Activation gate

The new activation routine rechecks:
- PCI vendor/device identity for the selected function.
- Persistent, non-faulted BAR mapping ownership and common/device/notify bindings.
- Exact identity between the Phase 682 DMA resource object and the initialized block adapter's queue and four DMA buffers.
- Device queue select, size, enable, descriptor, available and used register readbacks.
- ACKNOWLEDGE, DRIVER and FEATURES_OK status, with DRIVER_OK/FAILED/NEEDS_RESET clear.

Only after all checks pass does it enable PCI Bus Master through the existing readiness-gated PCI helper. It writes DRIVER_OK last and verifies status readback.

## Failure policy

If DRIVER_OK cannot be verified after Bus Master activation, the routine best-effort disables Bus Master, marks adapter and DMA resources FAULTED, and deliberately retains all allocations. Disabling Bus Master is not proof that in-flight DMA drained; explicit device reset and DMA quiescence remain required before memory reclamation.

## Scope boundary

This phase does not submit block requests, install interrupts, or claim production disk I/O. The existing adapter remains a caller-owned, serialized polling path. No SMP locking is added.

## Regression

Strict C11 tests cover successful end-to-end activation preconditions, stale queue-register rejection before Bus Master, and a simulated DRIVER_OK refusal that must fail closed while retaining DMA buffers.
