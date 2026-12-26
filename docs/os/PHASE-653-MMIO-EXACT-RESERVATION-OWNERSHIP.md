# Phase 653 — Exact MMIO Reservation Ownership

## Purpose

The PCI MMIO mapping transaction previously released a virtual reservation using only its base and size. A stale mapping object could therefore identify a later allocation if the allocator reused the same virtual range. Phase 653 adds an ownership token to the mapping lifecycle.

## Contract

- Backends may continue to use the legacy `reserve` / `release` callbacks.
- New backends should provide both `reserve_owned` and `release_owned`; providing only one is invalid.
- The reserve callback returns a nonzero generation/ownership token together with the virtual base.
- The mapping stores that token until release succeeds.
- Release receives the exact base, size, and token. A stale token must be rejected even if base and size match a newer reservation.
- The token is cleared only after the complete mapping transaction has been released.
- Mapping rollback and retry behavior remains unchanged: unmap must succeed before release is attempted.

## Scope

This phase hardens the mapping transaction contract. It does not yet select a kernel MMIO virtual-address arena, install page tables, enable PCI bus mastering, allocate device DMA, or access a VirtIO queue. The platform must still supply a safe arena and a page-table backend.

## Validation

The Phase 653 regression extends the existing MMIO transaction test to prove that a stale ownership token cannot release a live reservation and that retry with the exact token succeeds.
