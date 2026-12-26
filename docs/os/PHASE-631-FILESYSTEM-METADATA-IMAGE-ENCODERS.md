# Phase 631 — filesystem v3 metadata image encoders

The durable redo metadata transaction consumes complete block-rounded bitmap, inode-table and directory images. This phase adds the missing in-memory encoders needed to prepare candidate metadata without writing it to the home locations first.

- `nus_fs_inode_v2_table_encode` validates the complete candidate inode table, unique inode numbers, root directory presence, slot bounds, and serializes a zero-padded block image.
- `nus_fs_directory_record_v2_encode` validates parent/child inode references, directory parent type, names, duplicate names, record capacity and emits fixed 88-byte records with zero-filled unused records.
- Both encoders reject output buffers that alias their live input tables.

These functions only prepare memory images. They do not write disk blocks; the caller can pass all three complete images to `nus_fs_v3_metadata_commit_durable` after file data and extent maps have been flushed.

Run: `bash pengujian/os/uji_fs_v3_metadata_image_encoders_fase631.sh`.
