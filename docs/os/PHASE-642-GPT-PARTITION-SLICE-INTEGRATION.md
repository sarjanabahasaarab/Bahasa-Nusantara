# Phase 642 — GPT PARTUUID to bounded partition device

## Objective

Connect the read-only GPT discovery API from Phase 641 to the existing
partition-relative block-device adapter from Phase 625. A successful lookup
must produce a device whose LBA zero maps to the selected partition's first
LBA on the parent disk, and whose accessible capacity is exactly the selected
partition's block count.

## API

`nus_gpt_open_partition_by_partuuid` composes:

1. Protective MBR validation and primary/backup GPT discovery through the
   caller's trusted `nus_block_device`.
2. Canonical PARTUUID resolution using the validated GPT entry arrays.
3. Bounded slice initialization using
   `nus_partition_block_device_init`.
4. Atomic publication of the partition metadata, slice descriptor and
   caller-owned slice context.

The slice's context points to the caller-owned context object, not a temporary
stack object. The caller must retain the context, parent device and parent
callback context for the complete lifetime of the slice.

## Safety and failure contract

- The operation never writes to the parent disk.
- All GPT workspace memory is caller-owned; no allocation is performed.
- A flush callback is mandatory because this slice is intended to back durable
  filesystem operations.
- Output objects must be pairwise disjoint and must not overlap the parent
  descriptor, PARTUUID bytes, workspace descriptor or any scratch buffer.
- Outputs remain byte-for-byte unchanged on invalid arguments, GPT validation
  failures, device I/O failures, missing PARTUUID or slice initialization
  failure.
- Slice reads and writes are bounded to the selected partition. Out-of-range
  requests are rejected by the existing partition block-device adapter.
- The API does not probe or initialize hardware, select a disk, recover a
  filesystem journal, or mount NUSFS.

## Validation

The standalone native test covers successful PARTUUID-to-slice resolution,
correct parent-LBA translation, exact slice capacity, read/write bounds,
flush forwarding, missing PARTUUID atomicity, GPT I/O failure atomicity and
output/workspace alias rejection.

## Next integration boundary

The next stage must consume the returned slice in the existing NUSFS v3
journal-recovery and mount path using caller-provided mount workspaces. Hardware
controller activation and root-device identity policy remain separate
responsibilities; this phase does not silently choose a disk or format it.
