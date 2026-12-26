# Phase 637 — manifest-driven rootfs tree installation

Adds a manifest-driven tree installer that preflights the entire directory/file list before the first disk write, then processes entries in strict POSIX-path order. It validates relative paths and filesystem-compatible component names, requires parent directories to exist in the manifest before descendants, and maps each created directory path to its newly assigned inode.

For each directory it calls the atomic directory publisher. For each regular file it opens the corresponding source through a caller callback and invokes the Phase 636 streaming install path, which checks the source size and SHA-256 digest before atomically publishing inode and directory metadata.

Every entry is its own durable journal transaction. Earlier entries remain committed if a later source or write fails. Therefore the installer must target a new/inactive root partition and must not switch the boot configuration unless the entire tree install returns success. The caller supplies a monotonic transaction sequence and holds the exclusive filesystem mutation lock.

The input entries are expected to come from the Phase 633 signature-verified manifest. The C layer independently validates path syntax, ordering, parent relationships, file mode and source size; streaming copy verifies every file digest again. Symlinks remain unsupported and must be rejected by the manifest generator.

The integration test installs a nested `boot/kernel.bin` tree from a memory-backed source, remounts and verifies the file, then tests journal failure on a later file without making it visible.
