# Phase 645 — reproducible system seed module in the PC ISO

Builds a deterministic SVR4 newc archive from the repository-owned `assets/system-seed` tree. The archive contains Indonesian release/locale metadata and a boot-status note. It is added to the GRUB Multiboot2 module list as `nusantara-system-seed`.

The generated archive is validated by the freestanding Phase 644 newc parser before it is accepted by the dedicated test. The ISO build includes this module, and Phase 651/652 now consume it in the x86_64 boot path: the kernel reserves its physical pages, validates the newc archive, and mounts a bounded read-only metadata view. The view is not a complete root filesystem and does not provide /init or launch userspace.

## Important runtime boundary

The current x86_64 native boot entry does not yet consume Multiboot2 module tags or mount this archive. This seed intentionally has no `/init`; it is not a usable userspace or a complete root filesystem. Passing the module in GRUB is a transport integration milestone only, not proof of initramfs execution.

Build manually with `npx tsx scripts/build-system-seed.ts bin/nusantara-system-seed.cpio`.
Test with `bash pengujian/os/uji_system_seed_archive_fase645.sh`.
