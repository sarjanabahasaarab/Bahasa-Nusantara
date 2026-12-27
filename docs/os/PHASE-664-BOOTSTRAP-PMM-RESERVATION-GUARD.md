# Phase 664 — Preserve fixed and dynamic bootstrap reservations during DMA batch release

## Finding
Phase 662's native contiguous-release callback validated allocated/unavailable bitmap state, but initially did not repeat the bootstrap PMM's explicit fixed-reservation exclusion. A corrupted/stale ownership bitmap could make a fixed kernel/bootstrap page appear eligible for batch release. The callback also needs to honor dynamic exclusions collected from firmware memory-map descriptors, boot modules, and the framebuffer.

## Changes
- Mirror the complete fixed reservation catalog in the native BSP batch-release adapter.
- Read the normalized runtime reservation catalog and reject any frame intersecting a dynamic or fixed reservation.
- Fail closed if the runtime catalog count or any range record is malformed.
- Validate the managed-frame count and ensure the resulting free count cannot exceed the managed-frame total.
- Add native runtime regressions that simulate stale ownership metadata for a fixed reserved page and a temporary dynamic reservation, verifying neither can be released and metadata remains unchanged.
- Add a catalog parity test so C fixed exclusions cannot silently drift from the TypeScript boot reservation source.

## Concurrency
The callback remains BSP-only before AP startup. This phase does not make the native bitmap operation SMP-safe.
