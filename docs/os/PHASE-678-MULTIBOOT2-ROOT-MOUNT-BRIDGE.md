# Phase 678 — Multiboot2 PARTUUID to NUSFS v3 root mount bridge

## Purpose

The boot command-line parser already recognizes a bounded `root=PARTUUID=<uuid>` argument, and the storage stack already provides a GPT PARTUUID resolver and transactional NUSFS v3 durable mount. Phase 678 supplies the missing software bridge between those two interfaces.

## Implementation

- `09-multiboot2-root-mount.h/.c` define a caller-owned workspace and one bounded root-mount entry point.
- The entry point parses the Multiboot2 information block, rejects malformed input, distinguishes an absent root argument, and accepts only the supported PARTUUID root form.
- It delegates partition discovery and filesystem mounting to `nus_fs_mount_v3_from_partuuid`.
- Partition-discovery and filesystem-mount failures remain distinguishable.
- All buffers, arrays, devices, callback contexts, and outputs remain caller-owned and must outlive the mount. No hidden allocation or device discovery is performed.
- The existing transactional mount continues to publish the partition slice and live filesystem state only after successful validation.

## Regression coverage

The Phase 643 strict GPT-to-NUSFS integration fixture now mounts its test filesystem through a synthetic Multiboot2 command line containing `root=PARTUUID=...`, rather than calling the PARTUUID mount directly. The existing GPT, mount, journal and output-preservation assertions remain in force.

The dedicated workflow now runs when the new root-mount bridge files change.

## Explicit boundary

This is the software integration point after a parent block device is already initialized and serialized. It does not yet discover/activate hardware, allocate DMA or VirtIO queues, create a production block device, reserve all kernel workspace at boot, or wire the call into the native x86_64 boot callback. It does not claim a bootable persistent root filesystem in the current ISO.
