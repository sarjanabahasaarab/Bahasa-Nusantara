# Phase 644 — bounded initramfs newc archive parser

Adds a freestanding C parser/walker for the SVR4 newc `070701` archive format. It validates archive bounds, hexadecimal fields, 4-byte alignment, NUL-terminated names, path components, entry ordering, entry count, file types, normalized permissions, link counts, trailer and zero padding. It rejects symlinks, hard-linked regular files, device nodes, unsafe paths and case-fold collisions.

The parser does not allocate memory or copy file contents. Its callback receives borrowed path/data slices valid only during the callback. Statistics are published only after a valid trailer and archive padding; any malformed archive leaves the caller's statistics unchanged.

## Scope boundary

This is an archive parsing primitive, not yet a boot-time initramfs mount or userspace launcher. The x86_64 boot path must still pass a validated Multiboot2 module range to this parser, reserve it in the physical memory map, construct the initial filesystem namespace, and launch a supported userspace init process before this can be called an operational initramfs.

Run: `bash pengujian/os/uji_initramfs_newc_fase644.sh`.
