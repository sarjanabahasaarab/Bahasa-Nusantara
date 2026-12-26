# Phase 634 — atomic publication of filesystem directories

Adds `nus_fs_v3_publish_empty_directory` so the installer can build a nested directory tree before copying regular files. The operation clones the inode and directory tables, assigns a new directory inode, inserts the parent/name relationship, increments the parent directory link count, serializes candidate metadata, and commits bitmap/inode/directory images through the same durable redo transaction used by regular-file publication.

No data blocks are allocated for an empty directory in this format. The directory is not visible in memory until the journal commit succeeds. If the journal transaction fails, the mount is marked unavailable and must be remounted/recovered before further mutation.

The integration test now creates `/boot`, installs a regular file inside it, remounts the volume, and verifies the nested directory entry and file data. It also injects a journal failure for a second file and verifies that remount does not expose the uncommitted entry.

This enables directory-tree construction at the filesystem API layer. A host installer still needs to walk a signed manifest in parent-before-child order, create directories, stage each regular file with Phase 630, publish it with Phase 632, and maintain a transaction sequence under an exclusive filesystem lock.
