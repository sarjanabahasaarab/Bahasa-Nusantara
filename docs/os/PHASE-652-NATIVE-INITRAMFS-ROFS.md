# Phase 652 — native read-only initramfs root view

## Scope

The x86_64 boot path now mounts the already-reserved and validated system-seed archive through a bounded read-only filesystem view. The view provides:

- a synthetic `/` directory;
- exact lookup for canonical absolute paths;
- regular-file reads with offset and output-capacity bounds;
- directory metadata lookup;
- rejection of traversal, non-ASCII paths, malformed archives, and archives exceeding the fixed 256-entry bootstrap limit;
- fail-closed behavior: a failed mount clears the published mount state.

The archive remains borrowed from the reserved Multiboot2 module. Its physical pages must remain reserved and mapped for the entire lifetime of the view. No archive data is copied or mutated.

## Runtime constraints

- Initialization and lookup are designed for the single bootstrap CPU before SMP activation.
- Lookup walks the validated archive rather than allocating an index; this keeps the native payload small and avoids hidden allocator dependencies.
- The root view is read-only. There are no create, write, rename, unlink, permission mutation, or persistent storage operations.
- The current system-seed contains release/locale metadata only. This is **not** a complete operating-system root filesystem, does not contain `/init`, and does not launch userspace.

## Validation

Run `bash pengujian/os/uji_initramfs_rofs_fase652.sh`.

The test builds a valid newc fixture and checks mount, root/directory/file lookup, bounded reads, traversal rejection, missing paths, and invalid-archive rollback. The Phase 652 workflow also compiles and links the native kernel and checks the generated manifest. QEMU serial validation requires the read-only-root sentinel before the kernel boot sentinel.
