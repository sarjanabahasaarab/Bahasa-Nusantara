# Phase 654 — initramfs parent-directory validation

## Problem

The newc parser validates archive encoding, entry ordering, path syntax, file types, and bounds. It does not require an explicit directory record for every path prefix. Without an additional mount-time check, an archive could contain an orphan such as `orphan/file.txt`, or a file used as a parent such as `meta/child.txt` when `meta` is regular data.

## Change

The read-only root view now validates the directory hierarchy while mounting:

- Every slash-delimited parent prefix must match an earlier explicit directory entry.
- The synthetic root remains implicit.
- The newc parser's folded lexical ordering ensures a parent path is encountered before its descendants.
- The existing 256-entry limit bounds the temporary directory index.
- The archive is rejected fail-closed when a parent is absent or is not a directory.
- Capacity overflow remains distinct from malformed hierarchy.

No heap allocation, archive copy, writable state, or global scratch buffer is introduced. The temporary index is local to the mount operation and stores borrowed path pointers into the reserved archive.

## Tests

The Phase 652 host contract fixture now verifies:
- A valid directory and child file mount successfully.
- A file with a missing parent directory is rejected.
- A regular file used as a parent directory is rejected.
- A failed mount leaves the ROFS unmounted.

## Scope

This closes a namespace integrity gap; it does not add symlinks, hard links, mutation, persistent storage, a complete VFS, `/init`, or userspace process launch. The mounted view remains metadata-only and read-only.
