# Phase 686 — Native VirtIO root-mount bridge

## Problem

Phase 685 proved that a VirtIO Block adapter can supply reads and FLUSH to the Multiboot2 PARTUUID -> GPT -> NUSFS v3 mount path. However, the test manually populated the generic root-mount workspace. A production caller could accidentally pass a different flush context, a busy adapter, or a block device unrelated to the adapter.

## Change

The new `virtio-block-root-mount` bridge accepts the already initialized adapter, its generic block-device view, the bounded Multiboot2 information block, and caller-owned mount workspace.

Before mounting it verifies:

- Adapter is in READY state.
- Generic block device context is the exact adapter instance.
- Capacity and 512-byte sector size match.
- Read and write callbacks exist.
- The live VirtIO common configuration reports FEATURES_OK + DRIVER_OK and negotiated FLUSH.

It then copies the workspace descriptor and binds the exact parent device, adapter flush context, and VirtIO flush callback before invoking the transactional root mount. The caller's workspace descriptor is not modified.

## Validation

The Phase 685 integration fixture now exercises this bridge and verifies that a BUSY adapter is rejected before any mount I/O. A READY adapter completes the full synthetic VirtIO -> GPT PARTUUID -> NUSFS v3 root mount path.

Run:

```sh
bash pengujian/os/uji_virtio_nusfs_root_mount_fase685.sh
```

## Safety boundary

This bridge is not a PCI discovery or device activation implementation. PCI BAR resource ownership, MMIO mapping, feature negotiation, DMA provisioning, queue activation, Bus Master enable, DRIVER_OK, and hardware quiescence must already have been completed by the caller. The host test uses a fake controller and does not claim physical hardware or QEMU persistent-disk boot validation.
