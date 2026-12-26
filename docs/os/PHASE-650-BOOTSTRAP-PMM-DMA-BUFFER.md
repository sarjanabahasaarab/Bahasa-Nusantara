# Phase 650 — Bootstrap PMM DMA buffer bridge

## Scope
Bridge the actual boot-time single-frame PMM ABI into the generic DMA buffer contract. The allocator requests individual frames, verifies physical contiguity, alignment, max-address and direct-map reachability, then exposes one bounded DMA buffer.

## Safety
- BSP-only: the bootstrap PMM ABI is currently single-CPU.
- The allocator refuses fragmented frame runs and releases every acquired frame before returning failure.
- Ownership mismatch or failed frame release faults the allocator closed.
- This is allocation and alias validation only. It does not enable PCI Bus Mastering or issue device DMA.

## Validation
Host tests cover contiguous two-frame allocations, direct-map aliases, release accounting, fragmented runs and physical-address ceilings. The native QEMU probe also exercises the live bootstrap allocator before any device is allowed to DMA.

## Next
Phase 651 will connect the verified bootstrap DMA buffers to the VirtIO Block queue, enable Bus Master only after all queue state is stable, and test real block READ/WRITE/FLUSH against a disposable QEMU disk.
