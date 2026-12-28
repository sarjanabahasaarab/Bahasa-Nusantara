# Phase 685 — VirtIO-backed NUSFS v3 root mount

## Objective

Prove the complete software storage chain with one backing disk image and one block-device implementation: the DMA-backed VirtIO Block adapter is the parent device used by Multiboot2 root selection, GPT PARTUUID discovery, bounded partition slicing, and the recovery-first NUSFS v3 mount.

## Test path

1. Build a synthetic disk image with a protective MBR and reciprocal primary/backup GPT copies.
2. Place the existing formatted NUSFS v3 fixture inside the selected GPT partition.
3. Negotiate VirtIO FLUSH through the PCI common-configuration contract.
4. Publish a parent `nus_block_device` backed by the VirtIO DMA adapter.
5. Construct a bounded Multiboot2 command line containing `root=PARTUUID=...`.
6. Call `nus_mb2_mount_root_filesystem`, forcing GPT and filesystem metadata reads through the same VirtIO READ request path.
7. Verify the mounted NUSFS root namespace and flush forwarding through the partition slice.

The fake controller models DMA against the synthetic disk image. It validates software integration and callback contracts; it is not physical PCI, real DMA-coherency, or QEMU hardware evidence.

## Run

```sh
bash pengujian/os/uji_virtio_nusfs_root_mount_fase685.sh
```

## Boundaries

This phase does not yet wire a production VirtIO PCI device activation sequence into the native boot callback, provision production DMA memory from the live PMM, or claim an installable persistent desktop OS. Hardware enumeration/activation, reset recovery, boot-time workspace provisioning, and real QEMU disk boot remain separate validation gates.
