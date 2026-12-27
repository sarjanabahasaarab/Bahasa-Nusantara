# Phase 660 — DMA release ownership preservation

## Finding

The generic DMA release wrapper unconditionally erased the caller's buffer after invoking a void backend callback. The bootstrap and PMM allocators intentionally preserve the buffer metadata when frame release fails, because that metadata is required to retry cleanup. The wrapper erased that ownership record anyway, turning a recoverable failure into an unrecoverable leaked allocation. Invalid-allocation cleanup had the same issue.

## Changes

- Make the release callback postcondition explicit: clear every ownership field only after the allocation has been fully released; preserve all fields on failure.
- Return status from the generic release wrapper and detect whether the backend actually cleared ownership.
- Preserve metadata when cleanup of an invalid allocation fails; return a distinct error so the caller can retry.
- Extend the Phase 531 regression with failed-release retry and failed validation-cleanup cases.

## Safety

A failed release is not reported as success. Physical address, virtual address, length, and allocator token remain available for retry. DMA memory must not be reused until the backend confirms successful release.
