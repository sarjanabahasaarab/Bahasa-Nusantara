# Phase 653 — Read-only initramfs directory enumeration

## Scope

Phase 653 adds direct-child enumeration to the bounded read-only initramfs metadata view.

- `nus_initramfs_rofs_readdir()` enumerates only immediate children of a directory.
- The synthetic root `/` is enumerable without an archive directory record.
- Non-root directories must resolve to directory nodes before enumeration.
- The caller supplies a fixed output buffer. The function reports the total child count and returns `NUS_INITRAMFS_ROFS_CAPACITY` when the buffer is too small; the first `capacity` entries remain available.
- Returned path/data pointers are borrowed from the reserved archive. The archive must remain mapped and reserved.

## Explicit limitations

This does not add mutation, persistent storage, inode caching, concurrent/SMP access, symlink support, userspace, or `/init`. It is not a complete VFS or complete operating-system root filesystem. Parent-directory consistency for every archive path remains a separate validation concern.

## Validation

The Phase 652 host contract test now also checks root enumeration, nested directory enumeration, non-directory rejection, missing-directory rejection, and insufficient output capacity. CI must pass the host test and native kernel build before this phase is considered complete.
