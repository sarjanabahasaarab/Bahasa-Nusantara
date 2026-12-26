# Phase 648 — x86_64 PMM-backed DMA allocator

## Scope
Connect the physical frame allocator to the generic DMA buffer contract. Allocations are contiguous, bounded by the direct-map aperture and caller's inclusive physical ceiling, and resolved as complete virtual ranges. The allocator returns the exact requested byte length while retaining ownership of all backing pages.

Native x86_64 coherent-DMA callbacks use MFENCE at CPU/device ownership transitions. x86 cache coherence avoids explicit cache clean/invalidate operations, but ordering remains necessary.

## Safety
- The current direct map has a bounded 64 MiB physical aperture; DMA allocation cannot exceed it.
- Alignment, complete allocation range, max physical address and ownership token are validated.
- A failed release or ownership mismatch faults the allocator; no further allocation is allowed.
- This phase does not enable PCI Bus Mastering, negotiate VirtIO features, configure queues or perform device I/O.

## Validation
Strict host tests cover 16 KiB alignment, a multi-page allocation, direct-map alias, PMM free-frame conservation, coherent sync fences, exact release and max-address rejection.

## Next
Phase 649 will validate the full device lifecycle in QEMU. Bus Master Enable remains disabled until DMA buffers, queue addresses and callback lifetimes are validated.
