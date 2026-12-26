# Phase 632 — atomic publication of a staged regular file

This phase connects the v3 mount, inode-v2 table, directory-v2 records, extent-map reader, and durable redo metadata transaction into one regular-file publication operation.

The caller first stages file bytes and an extent map into blocks already reserved in the mounted bitmap and flushes them to stable media. The publication function then:
1. Verifies the map pointer, map blocks, data extents, exact logical block coverage, and allocation bits.
2. Validates the parent and root directory inodes, file name, metadata, sequence number, table capacity and private workspace separation.
3. Clones the live inode and directory tables into candidate arrays.
4. Adds the new inode and directory entry only to those candidate arrays.
5. Encodes complete bitmap, inode-table and directory images.
6. Commits all metadata images together through `nus_fs_v3_metadata_commit_durable`.
7. Publishes the candidate arrays to in-memory tables only after the journal transaction succeeds.

If validation or image construction fails before journal commit, staged blocks are released from the in-memory allocator and remain unreachable on disk. If the durable metadata transaction fails after it is attempted, the mount is marked unavailable; callers must remount and allow journal recovery before further allocation. The caller must hold an exclusive filesystem mutation lock and supply a monotonically increasing sequence greater than the last committed sequence.

This operation installs one regular file into an existing directory. It does not yet traverse a host rootfs tree, create nested directories, preserve symlinks, verify a signed package manifest, or install a bootloader. Those remain subsequent installer phases.

Run: `bash pengujian/os/uji_fs_v3_publish_staged_file_fase632.sh`.
