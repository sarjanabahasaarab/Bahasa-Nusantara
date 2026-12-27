# Phase 677 — Bootstrap DMA batch-release bitmap polarity

## Root cause

The Phase 676 QEMU diagnostic showed a DMA allocation at physical frame `0x21C000`, no overlap with the fixed reservation list, and no overlap with the dynamic reservation catalog. DMA synchronization succeeded, but buffer release returned `-3`.

The native x86_64 bootstrap PMM uses the free bitmap with this polarity:

- bit `1`: unavailable (allocated or reserved)
- bit `0`: free

The allocated-frame ownership bitmap uses bit `1` for owned and bit `0` for unowned. The single-frame `pmm_free_frame` implementation confirms this by atomically clearing the ownership bit and then clearing the free-bitmap bit, restoring ownership if the second operation fails.

The Phase 662 batch-release callback contradicted that contract: it rejected a set free-bitmap bit and then set the bit during release. Thus it rejected correctly allocated DMA frames.

## Fix

`bootstrap_release_run` now:

1. validates the complete range and rejects fixed/dynamic reservations;
2. requires both ownership and unavailable bits to be set for every frame;
3. performs no mutation until all frames pass validation;
4. clears both ownership and free-bitmap bits for every frame;
5. increments the free-frame counter only after the complete batch mutation.

This matches the established native single-frame PMM semantics while retaining all-or-nothing preflight and reservation guards.

## Regression coverage

Phase 664 static regression now asserts the bitmap polarity and ensures the batch-release path clears rather than sets the free bitmap. Existing Phase 650 DMA allocation/release tests, Phase 662 atomic release checks, Phase 664 fixed/dynamic reservation guards, native x86_64 QEMU boot, BIOS/UEFI installer boot, and Phase 581 ISO validation remain required.

## Scope

This is a BSP-only bootstrap PMM correction. It does not enable production SMP allocation, implement a complete root filesystem, or establish a final end-user installable OS image by itself.
