# Phase 628 — filesystem extent data writer

Adds a bounded file-data writer for caller-reserved filesystem extents. Before the first write it validates that logical extents are contiguous from block zero, physical extents are disjoint and within the device, every block starts at or beyond `first_data_lba`, and total allocated blocks exactly match the file length.

Each final partial block is zero-padded. `blocks_written` reports fully completed block writes if a device error occurs. A failed operation can leave bytes in blocks that must remain unallocated and unpublished. Callers must flush the data before publishing bitmap, inode, extent-map and directory metadata through the durable metadata transaction. This function does not allocate extents or mutate filesystem metadata.

Run: `bash pengujian/os/uji_file_data_write_extents_fase628.sh`.
