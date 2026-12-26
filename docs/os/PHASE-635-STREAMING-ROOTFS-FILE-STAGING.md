# Phase 635 — streaming rootfs file staging with SHA-256

Adds a portable incremental SHA-256 implementation and a streaming filesystem file-staging API. The source callback supplies exact byte ranges by offset; the staging function keeps only one filesystem block in RAM, allocates and coalesces data extents, hashes bytes as they are copied, zero-pads the final block, and compares the computed digest with the signed manifest's expected SHA-256 value.

Only after the digest matches does it flush file data, allocate a contiguous extent-map region, encode/write the map, and flush again. Any source, device, digest, allocation, or flush failure releases every newly reserved bitmap block and leaves output values unpublished. Empty files are accepted only when the expected digest matches SHA-256 of the empty byte string.

This API is the large-file counterpart to the buffer-based Phase 630 staging function. It does not publish inode or directory metadata; call the atomic Phase 632/634 publication API only after it returns success. The caller must keep the source immutable during the read and hold the filesystem mutation lock.

Run: `bash pengujian/os/uji_fs_file_stage_stream_sha256_fase635.sh`.
