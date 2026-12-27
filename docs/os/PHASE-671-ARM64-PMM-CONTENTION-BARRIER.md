# Phase 671 — Deterministic ARM64 PMM contention start

Phase 669 proved that the production ARM64 PMM guard and physical-frame allocator
work with two QEMU Cortex-A57 CPUs and that both CPUs receive disjoint frame
batches. Phase 671 strengthens the test synchronization so the two allocators
cannot start at unrelated times.

## Barrier protocol

- The secondary PE publishes `secondary_pmm_ready` after its per-CPU context
  becomes ONLINE, then waits for the shared start flag.
- The BSP waits until the secondary PE has reached that barrier.
- The BSP publishes the shared start flag with release ordering.
- Both PEs begin their 128-frame allocation batch after observing the same
  acquire/release handoff.
- The existing duplicate-frame check, free operation, and free-frame accounting
  checks remain mandatory.

The QEMU workflow now requires both barrier-ready and barrier-released serial
markers in addition to the Phase 669 pass markers.

## Scope

This makes the two-PE contention start deterministic at the harness level. It
does not prove a fixed number of lock collisions, validate more than two PEs,
or enable SMP startup in the production desktop boot path. FIQ/SError handlers
remain outside the PMM calling contract.
