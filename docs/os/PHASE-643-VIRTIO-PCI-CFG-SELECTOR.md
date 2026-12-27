# Phase 643 — VirtIO PCI_CFG selector handling

## Problem

The modern VirtIO PCI capability list may contain the optional PCI_CFG
capability (cfg_type 5). Its BAR, offset and length fields are selectors used
for PCI configuration-space access; they are not an MMIO mapping descriptor.
An unprogrammed selector can expose the reset sentinel BAR=0xff with
length=0. Treating that tuple as an MMIO region rejects an otherwise valid
VirtIO Block function during read-only PCI discovery.

## Change

The parser now recognizes the unprogrammed PCI_CFG sentinel and normalizes its
non-addressable region fields to zero. It does not map or access this selector.
A PCI_CFG tuple that claims a normal BAR region remains subject to BAR,
non-zero-length and overflow validation. The same strict checks apply to the
required Common, Notify, ISR and Device MMIO capabilities.

The parser also records capability types as they are accepted, so duplicate
region types fail closed instead of being silently appended.

## Verification

The Phase 529 strict C11 parser test covers ordinary capabilities, the
unprogrammed PCI_CFG sentinel, invalid BAR values, zero-sized MMIO regions,
overflowing ranges, malformed lists and duplicate types. The full native QEMU
boot and PC ISO validation are required before this fix is considered
integrated; passing the host parser test alone is not evidence that a disk
controller has been activated or that the root filesystem has mounted.
