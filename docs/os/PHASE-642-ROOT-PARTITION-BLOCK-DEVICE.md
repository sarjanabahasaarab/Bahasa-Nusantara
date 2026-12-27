# Phase 642 — Open root partition as a bounded block device

Integrates the existing `nus_gpt_open_partition_by_partuuid` API from `20-gpt-partition-device.c` into the native GPT reader test contract. The opener performs read-only protective-MBR/GPT discovery, validates both GPT copies, resolves the requested PARTUUID, and then publishes a partition-relative `nus_block_device` view using the existing partition block-device adapter. No duplicate resolver API is added to the GPT reader.

The returned device has LBA zero at the selected partition's first LBA and a total block count equal to the exact inclusive GPT partition extent. Reads and writes are range-checked by the adapter; requests at or beyond the partition end are rejected and cannot reach adjacent partitions. The parent disk is never formatted or written during discovery/open.

The opener publishes context, slice and partition metadata only after successful discovery and adapter initialization. If the parent supports writes, a flush callback is mandatory so durable filesystem code can use the partition's flush bridge. A writable parent without a flush callback is rejected.

All I/O uses caller-owned scratch buffers. The caller must retain the parent device, workspace, partition context and flush context for the lifetime of the returned slice.

Tests use a mock GPT disk to verify the actual first/last-LBA mapping, reads at slice LBA 0, writes at the final valid slice block, rejection of reads/writes exactly at the end, flush forwarding, and refusal to open a writable parent without a flush callback.

This phase does not format the partition or mount NUSFS. The next stage must validate the filesystem's journal reservation/layout contract and run recovery-first mount against this partition-relative device before the root filesystem can be considered available.
