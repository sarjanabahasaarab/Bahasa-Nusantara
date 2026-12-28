# Phase 687 — VirtIO PCI BAR resource probing

## Objective

Close the gap between read-only VirtIO PCI capability discovery and the MMIO owner, which requires trusted BAR sizes from a platform resource manager.

## Implementation

`virtio-block-pci-resources` accepts a discovered VirtIO Block candidate and explicit device-quiesced evidence. It verifies the live PCI identity and required common/device/notify capabilities, invokes the existing guarded BAR sizing transaction, then validates that every referenced BAR is an assigned memory BAR with a page-aligned size and that each capability range is wholly contained by that BAR.

The resulting `trusted_bar_sizes[6]` can be passed to `nus_virtio_blk_pci_mmio_owner_init()`. The routine verifies PCI Bus Master remains disabled after sizing.

## Safety

BAR sizing temporarily writes sizing masks to PCI BAR registers. It is only permitted when the caller guarantees the function is quiesced and serializes config-space access. The existing probe disables I/O decode, memory decode, and Bus Master during the transaction, restores BAR values and decode state, and deliberately leaves Bus Master disabled. This phase does not map BARs, assign addresses, allocate DMA, negotiate features, or activate the device.

## Validation

```sh
bash pengujian/os/uji_virtio_block_pci_resources_fase687.sh
```

The fake PCI test checks refusal without quiescence, 32-bit and 64-bit BAR sizing, capability containment, BAR restoration, and Bus Master remaining disabled. It is not physical-device validation.
