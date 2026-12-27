# Phase 662 — Atomic bootstrap DMA release

## Finding
The bootstrap DMA adapter released multi-frame buffers by calling the single-frame PMM release entry point repeatedly. A failure after one or more successful calls could partially free a live DMA range while retaining metadata for the whole buffer.

## Changes
- Require an explicit atomic contiguous-run release callback in the bootstrap DMA allocator contract.
- Validate the callback and require the full range to be released as one operation.
- Keep the single-frame callback only for rolling back a separately allocated invalid frame.
- Provide the native BSP bootstrap probe with a range callback that validates every ownership/free bit before changing any bitmap bit.
- Reduce the native probe allocation to one page; the range callback remains exercised by the host regression.

## Concurrency contract
The native bootstrap PMM bitmap callback is deliberately BSP-only and runs before AP startup. It is not an SMP allocator primitive. Before this callback can be used after AP startup, the PMM must provide a shared lock/atomic range operation used consistently by allocate, single-frame free, and range free.

## Validation
The Phase 662 host regression checks that a failed batch release does not release any frame and that ownership metadata remains intact.
