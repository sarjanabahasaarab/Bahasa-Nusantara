# Phase 649 — QEMU VirtIO Block PCI boot discovery

## Goal

Prove that the running x86_64 kernel can discover a real modern VirtIO Block PCI function supplied by QEMU, rather than relying only on a host-side fake PCI configuration test.

## Changes

- Link the freestanding memory primitives, VirtIO PCI capability parser and Phase 646 read-only block-device discovery into the native kernel payload.
- Run the discovery from the Ring 0 boot PCI probe before the kernel boot sentinel.
- Attach a 64 MiB raw disk to QEMU as `virtio-blk-pci,disable-legacy=on`.
- Require the serial sentinel `NUSANTARA_VIRTIO_BLK_PCI_DISCOVERY_OK count=0x00000001`.

## Safety boundary

This is a real-device PCI enumeration test, not yet storage I/O:
- Reads PCI configuration space only.
- Does not size or alter BARs.
- Does not enable PCI Memory Space or Bus Master.
- Does not map device capabilities, allocate DMA for the device, negotiate features, activate queues, or mount a filesystem.

## Validation

`pengujian/os/uji_pci_boot_fase528.sh` builds the kernel and ISO, boots QEMU with the attached virtual disk, and requires the new discovery sentinel in the serial log in addition to existing PMM and kernel boot sentinels.

## Next

Phase 650 will bridge the bootstrap PMM frame ABI to DMA buffer ownership and perform the first controlled VirtIO Block queue activation in QEMU. Root filesystem mounting must wait until the block read/flush path is proven.
