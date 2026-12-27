# Phase 643 — VirtIO PCI_CFG selector handling

## Problem

The modern VirtIO PCI capability list may contain the optional PCI_CFG
capability (cfg_type 5). Its BAR, offset and length fields are selectors used
for PCI configuration-space access; they are not an MMIO mapping descriptor.
An unprogrammed selector can expose the reset sentinel BAR=0xff with
length=0. Treating that tuple as an MMIO region rejects an otherwise valid
VirtIO Block function during read-only PCI discovery.

## Change

The parser now treats PCI_CFG as an optional configuration-space selector,
not as an MMIO region. It normalizes its BAR, offset and length fields to zero
regardless of firmware/QEMU selector values (including BAR=0 with length=0 or
BAR=0xff with offset=UINT32_MAX). This read-only discovery path never maps or
accesses the selector. The strict BAR, non-zero-length and overflow checks
remain in force for the required Common, Notify, ISR and Device MMIO regions.

The parser also records capability types as they are accepted, so duplicate
region types fail closed instead of being silently appended.

## Verification

The Phase 529 strict C11 parser test covers ordinary capabilities, PCI_CFG
selectors with both BAR=0 and BAR=0xff reset values, invalid MMIO BAR values,
zero-sized MMIO regions,
overflowing ranges, malformed lists and duplicate types. The full native QEMU
boot and PC ISO validation are required before this fix is considered
integrated; passing the host parser test alone is not evidence that a disk
controller has been activated or that the root filesystem has mounted.
