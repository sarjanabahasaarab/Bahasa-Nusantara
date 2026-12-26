# Phase 650 — Bootstrap PMM DMA buffer bridge

## Scope
Bridge the actual boot-time single-frame PMM ABI into the generic DMA buffer contract. The allocator requests individual frames, verifies physical contiguity, alignment, maximum physical address and direct-map reachability, then exposes one bounded DMA buffer.

## Ownership and failure behavior
- BSP-only: the bootstrap PMM ABI is currently single-CPU.
- The allocator refuses fragmented frame runs and attempts to release every frame acquired before returning an allocation failure.
- A failed frame release faults the allocator closed. Cleanup continues attempting the remaining frames in the owned run; it does not stop at the first failed release.
- A release callback validates the allocator token, buffer range and direct-map alias before returning frames.
- If a release fails, the allocator remains faulted and the buffer descriptor is not cleared by the platform callback. The memory must not be reused by the caller.
- The allocator never formats storage and does not change PCI command bits.

## Validation
The host contract test covers:
- contiguous multi-page allocation and exact physical-to-virtual direct-map alias;
- exact frame addresses returned on successful release;
- non-contiguous allocation rejection and cleanup of both the unexpected frame and the already-owned run;
- maximum physical-address rejection;
- partial allocation failure where one release fails, proving cleanup still attempts all remaining frame releases;
- explicit release failure, allocator fault closure and preservation of the outstanding buffer descriptor.

The native QEMU boot probe exercises the live bootstrap PMM allocator, checks the direct-map alias, runs the architecture DMA synchronization fences and releases the allocation. This probe validates allocator integration only; it does not submit device DMA.

## Safety boundary
This phase does not enable PCI Bus Mastering, negotiate VirtIO features, activate a queue or issue disk I/O. Those actions require a later phase to prove that all device-visible memory and queue state are stable before the device can access them.

## Next
Phase 651 must complete PCI BAR resource validation and safe MMIO mapping before VirtIO queue activation. The actual block READ/WRITE/FLUSH path is a separate integration milestone and must be tested against a disposable QEMU disk before NUSFS root mounting is connected.
