# Phase 665 — PMM synchronization guard contract

## Purpose
The generic physical-frame allocator previously relied entirely on external serialization. This phase adds an optional platform-supplied guard around every public PMM mutation and its state queries.

## Contract
- Install the paired acquire/release callbacks with `nusantara_os_pmm_set_guard` during single-CPU bootstrap, before APs or concurrent callers are enabled.
- The acquire callback must serialize every caller sharing this allocator, save/disable local interrupts, and return the saved per-call state through its token; release receives that same token and restores the exact prior interrupt state. An x86 platform may adapt the existing IRQ-save page-table spinlock; an AArch64 platform must provide its own equivalent.
- Allocation, contiguous allocation, DMA allocation, reservation, single-frame free, contiguous free, and frame-count queries all use the same guard.
- Supplying only one callback is rejected. A second guard installation is rejected. Reinitialization clears the configured guard and must only happen while the allocator is quiescent.
- If no guard is installed, the allocator remains BSP-only or requires external serialization. This phase does not silently claim SMP safety.
- Guard callbacks must not re-enter the same PMM instance.

## Validation
The Phase 665 host test runs eight concurrent workers repeatedly allocating and freeing frames through one mutex-backed guard, then verifies that all frames are free and accounting is intact. The workflow also cross-compiles the portable PMM source for AArch64.

## Scope boundary
This is a synchronization contract and host contention regression, not proof that the boot path has wired the platform IRQ-safe lock on every architecture. SMP readiness requires platform integration, AP startup ordering, and QEMU/hardware validation.
