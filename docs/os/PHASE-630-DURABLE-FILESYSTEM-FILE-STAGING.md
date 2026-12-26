# Phase 630 — durable filesystem file staging

This phase joins the v3 block allocator, bounded file-data writer, extent-map encoder/store format, and stable-media flush callback into one staging operation.

The caller supplies a mounted allocator whose first allocatable block equals the filesystem data-region start. The helper reserves data blocks, coalesces adjacent allocations into logical extents, reserves a contiguous extent-map region (the inode-v2 format stores one map LBA and block count), writes file bytes with a zero-padded tail block, flushes data, writes the extent map, then flushes again. Only then are the extent-map pointer, extent list, and completed data-block count returned.

If allocation, data write, flush, or extent-map write fails, every newly reserved bitmap block is released and the output values remain unchanged. Bytes already written may remain in now-free blocks; they are unreachable and must not be published. A successful stage is still not a visible file: the caller must create/update the inode record and commit the bitmap, inode table, and directory table together through `nus_fs_v3_metadata_commit_durable`. That metadata commit is deliberately outside this helper so callers can construct a complete candidate transaction first.

This stage helper does not traverse host directories, follow symlinks, preserve host ownership, or compute package SHA-256. Those are responsibilities of the trusted image builder/manifest verifier before bytes are passed to this API.

Run: `bash pengujian/os/uji_fs_file_stage_durable_fase630.sh`.
