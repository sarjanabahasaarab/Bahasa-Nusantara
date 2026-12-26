# Phase 636 — end-to-end streaming regular-file installation

Adds one orchestration API that connects the verified streaming stage (Phase 635) to atomic metadata publication (Phase 632/634). The caller supplies an offset-based source reader, expected SHA-256 digest, target parent directory, metadata, a monotonically increasing transaction sequence, and disjoint workspaces.

The API:
1. Streams the source into newly allocated data extents using one filesystem block of RAM.
2. Computes SHA-256 while copying and rejects any mismatch.
3. Flushes file data, writes the extent map, and flushes it.
4. Verifies the staged map and allocation bits.
5. Builds candidate inode and directory images and commits them atomically through the redo journal.
6. Updates in-memory tables only after the journal commit succeeds.

If staging fails, the streaming stage releases its allocations. If metadata publication fails before the journal transaction is attempted, the wrapper releases staged allocations. If the mount becomes unavailable because the journal outcome is uncertain, it does not release blocks; the caller must remount and recover before further mutation.

The integration test now uses the complete source-reader → SHA-256 → data/map write → inode/directory commit path for `/boot/kernel.bin`, remounts and reads the file back, then injects a journal write failure for a second file and verifies the file remains invisible after recovery.

The caller must hold the exclusive filesystem mutation lock and ensure the source remains immutable. This installs regular files into existing directories; recursive manifest traversal, safe symlink handling, package signature policy, and bootloader installation remain separate phases.
