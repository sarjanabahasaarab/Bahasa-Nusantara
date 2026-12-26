# Phase 633 — deterministic rootfs manifest and integrity verification

The host-side rootfs staging verifier creates a deterministic manifest from an immutable staging directory. Each regular file receives a SHA-256 digest, byte size and normalized mode (0644 or 0755); directories are recorded as 0755. Entries are sorted by POSIX relative path and case-fold collisions are rejected for cross-platform image consistency.

Security policy in this phase:
- Reject symlinks and hard links rather than following them.
- Reject special files, setuid/setgid/sticky bits, path traversal, absolute paths, backslashes, non-NFC names, control characters, non-ASCII or over-63-byte path components, paths longer than 4096 bytes, and oversized files. Path components are restricted to the filesystem's supported ASCII letters, digits, dot, underscore and hyphen set.
- Open regular files with `O_NOFOLLOW` where supported and compare file identity/size/timestamps before and after hashing.
- Verify a detached Ed25519 signature over the canonical JSON manifest using a caller-supplied trusted public key.
- Rebuild the manifest and compare every path, size, mode and digest before accepting the staging tree.

The staging tree must remain immutable while the manifest is generated and verified. The public key trust root must come from the release process, not from the image being verified. This is a host build/verification layer; the kernel does not yet mount or authenticate signed rootfs manifests itself.

Symlinks are intentionally rejected in this phase. A standard Linux root filesystem commonly uses symlinks, so a later phase must add a no-follow, relative-target-only symlink inode representation and copy policy before claiming general-purpose Linux rootfs compatibility.

Run: `npm run test:rootfs-manifest-v633`.
