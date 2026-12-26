# Phase 632 — atomic publication of a staged regular file

This phase connects the v3 mount, inode-v2 table, directory-v2 records, extent-map reader, and durable redo metadata transaction into one regular-file publication operation.

The caller first stages file bytes and an extent map into blocks already reserved in the mounted bitmap and flushes them to stable media. The publication function verifies the map pointer, allocation bits, exact logical coverage and data-region bounds; validates parent/root directories and the file name; clones the inode and directory tables; adds the new inode and directory entry only to candidate arrays; encodes complete bitmap, inode-table and directory images; and commits them together through `nus_fs_v3_metadata_commit_durable`. In-memory tables are updated only after the journal transaction succeeds.

Pre-commit image/validation failures release the staged blocks from the in-memory allocator. If the journal transaction is attempted and fails, the mount is marked unavailable; remount and journal recovery are mandatory before further allocation. The caller must hold the exclusive filesystem mutation lock and supply a monotonically increasing sequence greater than the last committed sequence.

This phase installs one regular file into an existing directory. It does not yet traverse a host rootfs tree, create nested directories, preserve symlinks, verify a signed package manifest, or install a bootloader. Those remain subsequent installer phases.

Run: `bash pengujian/os/uji_fs_v3_publish_staged_file_fase632.sh`.
