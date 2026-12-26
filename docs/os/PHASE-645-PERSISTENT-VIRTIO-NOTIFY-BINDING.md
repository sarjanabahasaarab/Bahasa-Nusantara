# Phase 645 — Persistent VirtIO PCI notify binding

## Problem

The earlier `nus_virtio_pci_notify_mapped_queue` helper creates a temporary
callback context and uses it only for one immediate notification. That is safe
for the one-shot helper, but it cannot be retained by the Phase 644
`nus_virtio_blk_block_device` adapter, which may issue many reads, writes and
flushes over the lifetime of a mounted filesystem.

## Change

Add `nus_virtio_pci_notify_bind_mapped_region`. It binds a parsed notify
capability and mapped MMIO region to a caller-owned
`nus_virtio_pci_notify_binding` and returns a `nus_virtio_notify_io` whose
context points to that persistent binding.

The binding copies the platform's MMIO write and barrier function pointers and
platform context. It does not retain the temporary platform descriptor itself.
The mapped region descriptor and platform callback context must remain alive
for the lifetime of the resulting notify callbacks.

The original one-shot helper now uses the same binder internally, preserving
its existing validation return codes and immediate notification behavior.

## Safety

- Output descriptors are initialized empty before validation.
- Binding and notify output objects must be disjoint from each other and from
  the input capability, mapped-region descriptor and platform descriptor.
- The caller owns the binding storage and must keep it alive.
- The region's mapped MMIO backing and platform callback context must outlive
  all notification calls.
- This helper does not map BARs, enable PCI memory space or bus mastering,
  negotiate features, configure queues, or perform DMA.

## Test

The Phase 538 host test now verifies that a persistent callback remains usable
after the original platform descriptor's callback fields are cleared. It also
continues to verify offset calculation, queue index forwarding, barrier order
and invalid capability/region handling.

The existing workflow compiles with strict C11 warnings and runs the expanded
test.
