# Phase 626 — GPT partition-bound filesystem formatting

Phase 587 already provides an explicitly authorized, durable filesystem v3 formatter. Phase 625 provides a bounded partition-relative block-device adapter. Phase 626 joins them: the formatter receives a slice whose LBA zero is the selected partition's first LBA and whose capacity is exactly the partition length.

The adapter rejects a partition range outside the parent disk before formatting. The v3 formatter continues to verify the exact target geometry, device identity, explicit confirmation phrase, workspace capacities/aliases, journal capacity, and durable flush callback. The test uses a parent disk with sentinel bytes outside the selected partition and verifies those bytes remain unchanged.

The installer must still supply a GPT-validated partition snapshot, a trusted device identity and an exclusive device lock. The API does not discover hardware or itself establish trust in the identity supplied by the caller.

Run: `bash pengujian/os/uji_fs_v3_partition_formatter_fase626.sh`.
