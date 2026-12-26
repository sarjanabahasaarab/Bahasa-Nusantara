# Phase 646 — Read-only VirtIO Block PCI discovery

## Scope

Enumerate modern VirtIO Block PCI functions (vendor 0x1AF4, device 0x1042) using the existing serialized CF8/CFC configuration transport. Respect the multifunction bit in function zero and parse each matching function's modern vendor capability list.

## Safety boundary

This phase is strictly read-only with respect to PCI configuration and the device:
- Does not probe, assign, or resize BARs.
- Does not set PCI Memory Space Enable or Bus Master Enable.
- Does not map MMIO, allocate DMA, negotiate features, activate queues, or issue disk I/O.
- Returns every valid candidate up to caller-provided capacity and reports malformed capability lists separately.

The caller selects the bus interval and owns the output array. An insufficient output capacity is reported rather than writing out of bounds.

## Validation

The host contract test covers a multifunction PCI slot, one valid modern VirtIO Block function with common/notify/device capabilities, a malformed matching function, capacity bounds, and balanced PCI transport locking.

## Next

Phase 647 will validate and map firmware-assigned BAR resources and bind common/device/notify MMIO contexts. It must use trusted resource sizes and must not enable bus mastering. Kernel PMM-backed DMA remains a separate prerequisite before any device DMA is enabled.
