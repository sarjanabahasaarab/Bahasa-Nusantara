# Phase 643 — Mount NUSFS v3 by GPT PARTUUID

## Objective

Provide one recovery-first entry point that starts from a trusted parent block
device, resolves a canonical GPT PARTUUID, creates a bounded partition-relative
device, and mounts NUSFS v3 on that slice.

## Data path

`nus_fs_mount_v3_from_partuuid` composes the existing storage layers:

1. Read and validate the protective MBR.
2. Validate primary and backup GPT headers and entry arrays.
3. Resolve the requested PARTUUID.
4. Create a partition-relative block-device view whose LBA zero is the selected
   partition's first LBA and whose capacity is exactly the selected partition.
5. Adapt the parent device's real flush operation to the partition slice.
6. Invoke `nus_fs_mount_v3_durable`, which performs scoped journal recovery
   before loading and validating bitmap, inode extents and directory metadata.
7. Publish the long-lived partition context, slice descriptor and GPT partition
   information only after the filesystem mount succeeds.

## Failure and safety contract

- GPT discovery is read-only. This API never formats a disk or partition.
- The only writes during mount are those required by the existing validated,
  scoped journal recovery protocol inside the selected partition.
- The GPT workspace is caller-owned and must remain alive for the call.
- The returned partition context and device descriptor must remain alive for
  the complete lifetime of the mounted filesystem and subsequent storage I/O.
- The parent block-device descriptor, callback context and flush operation
  must outlive the returned slice.
- A real parent flush callback is mandatory; a software-only queue drain is
  not sufficient for the durable journal contract.
- Partition context, slice and partition metadata outputs remain unchanged if
  GPT discovery fails or if the filesystem mount fails.
- Filesystem mount outputs retain the atomic publication guarantees of
  `nus_fs_mount_v3_durable`.
- The filesystem superblock's block size and total block count must exactly
  match the selected partition-relative device.

## Tests

The integration test builds a parent disk image containing a protective MBR,
reciprocal GPT copies and an NUSFS v3 volume inside one partition. It verifies:

- PARTUUID resolves to the expected partition start and exact capacity.
- NUSFS v3 mounts through the returned partition-relative device.
- Slice LBA zero reads the partition superblock, not the parent MBR.
- The root namespace is available after mount.
- Missing PARTUUID does not replace the existing mount or output descriptors.
- Parent-device read failure stops before filesystem mount and preserves live
  mount and partition outputs.

Run with:

```sh
bash pengujian/os/uji_fs_mount_v3_partuuid.sh
```

## Not yet an installed or bootable OS

This phase completes a software storage path over a supplied block-device
interface. It does not discover or initialize a physical NVMe, AHCI/SATA, USB
mass-storage or SD controller; select the root device from firmware; configure
a boot-time memory allocator; or demonstrate an actual boot in QEMU or on
hardware. Those remain separate milestones.

## Next phase

Phase 644 should connect a real, tested hardware block-device driver to the
same parent block-device contract, starting with one explicitly selected PC
controller path. It must preserve the GPT and filesystem layers above it and
validate controller I/O, flush semantics, error recovery and QEMU disk images
before enabling automatic root mounting.
