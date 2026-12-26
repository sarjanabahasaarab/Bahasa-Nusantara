# Phase 625 — Partition-relative block device

The v3 filesystem formatter expects a block device whose LBA zero is the selected partition's first block. This adapter constructs that bounded view over a parent disk device and rejects reads/writes outside the selected partition before forwarding I/O.

The context and returned slice are caller-owned and must remain alive. The adapter preserves the parent block size, exposes only the partition block count, and provides an optional flush forwarder suitable for the durable filesystem journal. A durable formatter must be given a real parent flush callback; absence of one fails closed.

This adapter does not discover GPT partitions, authenticate device identity, or authorize formatting. The installer must derive the partition start/length from a validated GPT snapshot, bind the target identity, request explicit destructive authorization, and keep the slice context alive throughout formatting.

Run: `bash pengujian/os/uji_partition_block_device_fase625.sh`.
