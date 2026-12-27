# Phase 661 — Atomic contiguous PMM release

## Finding

The PMM-backed DMA adapter released a contiguous DMA allocation by calling the single-frame free operation in a loop. If a later frame failed validation, earlier frames had already been returned to the allocator while the DMA buffer retained its full ownership metadata. That partial commit could permit memory reuse while the device buffer was still considered live.

## Changes

- Add `nusantara_os_pmm_free_contiguous`, which validates that the complete physical run is managed, contiguous, and allocated before changing any frame state.
- Commit all frame-state changes only after every frame passes validation.
- Switch the PMM-backed DMA adapter to the atomic range-release API.
- Add regressions proving a failed batch release does not free any remaining allocated frame and that the DMA adapter preserves buffer metadata and faults closed.

## Scope

This phase covers the PMM-backed DMA adapter. The earlier bootstrap callback interface releases individual frames and remains separately guarded by its fault-closed behavior; its API requires a dedicated range-release contract before it can provide the same atomic guarantee.
