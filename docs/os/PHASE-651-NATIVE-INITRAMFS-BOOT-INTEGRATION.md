# Phase 651 — Native initramfs module reservation and validation

The x86_64 boot callback now has a dedicated integration point for discovering the named Multiboot2 system-seed module, reserving every intersecting physical page in the bootstrap PMM free-frame bitmap, resolving the byte range through the bounded direct map, and validating the complete newc archive.

Reservation preflights the entire page range before changing the free bitmap or counter. A range overlapping a frame currently owned by the native allocator fails closed. Pages already unavailable and not allocator-owned remain unavailable. The module is never released after a parser failure.

## Explicit boundary

This phase does not create a VFS namespace, mount the archive as `/`, execute `/init`, provide a complete root filesystem, or certify physical hardware. The seed archive remains metadata-only.

## Validation

- `bash pengujian/os/uji_initramfs_native_boot_fase651.sh`
- Native kernel build and QEMU boot validation through the existing release workflow.
- CI manifest assertions distinguish parser invocation from root mounting.
