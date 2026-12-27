# Phase 663 — DMA acquire must preserve existing ownership

## Finding
The generic DMA acquire helper cleared all output fields before calling the allocator. If a caller accidentally reused a buffer that still owned memory, the helper silently discarded its ownership token and address, leaking the allocation and making safe release impossible.

## Changes
- Require the output DMA buffer to be empty/zero-initialized before acquisition.
- Reject a non-empty buffer with -7 before modifying it or invoking the allocator.
- Document the output-buffer precondition.
- Initialize the Phase 531 test buffer explicitly and add a regression proving a live allocation remains byte-for-byte unchanged on rejected reacquisition.

## Validation
The focused strict-C11 workflow compiles and runs the ownership regression.
