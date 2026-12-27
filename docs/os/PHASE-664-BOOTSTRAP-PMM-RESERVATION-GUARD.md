# Phase 664 — Preserve fixed bootstrap reservations during DMA batch release

## Finding
Phase 662's native contiguous-release callback validated the allocated and unavailable bitmaps, but did not repeat the bootstrap PMM's explicit fixed-reservation exclusion. A corrupted/stale ownership bitmap could therefore make a fixed kernel/bootstrap page appear eligible for batch release.

## Changes
- Mirror the complete fixed reservation catalog in the native BSP batch-release adapter.
- Reject a run containing any reserved frame before mutating either bitmap.
- Validate the managed-frame count and ensure the resulting free count cannot exceed the managed-frame total.
- Add a native runtime regression that deliberately simulates stale ownership bits on the reserved 2 MiB page and verifies the callback refuses to release it without changing metadata.
- Add a catalog parity test so C exclusions cannot silently drift from the TypeScript boot reservation source.

## Concurrency
The callback remains BSP-only before AP startup. This phase does not make the native bitmap operation SMP-safe.
