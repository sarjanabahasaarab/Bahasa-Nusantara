# Phase 645 — reproducible system seed module in the PC ISO

Builds a deterministic SVR4 newc archive from the repository-owned `assets/system-seed` tree. The archive contains Indonesian release/locale metadata and a boot-status note. It is added to the GRUB Multiboot2 module list as `nusantara-system-seed`.

The generated archive is validated by the freestanding Phase 644 newc parser before it is accepted by the dedicated test. The ISO build includes this module, and Phase 651/652 now consume it in the x86_64 boot path: the kernel reserves its physical pages, validates the newc archive, and mounts a bounded read-only metadata view. The view is not a complete root filesystem and does not provide /init or launch userspace.

## Important runtime boundary

The x86_64 native boot path reserves the Multiboot2 module, validates the newc archive, and mounts a bounded read-only metadata view. Phase 725 adds a freestanding static ELF64 x86_64 `/init` payload to the generated archive and validates its structure. The current kernel still does not load or launch `/init`; this is not yet a complete userspace or persistent root filesystem.

Build manually with `npx tsx scripts/build-system-seed.ts bin/nusantara-system-seed.cpio`.
Test with `bash pengujian/os/uji_system_seed_archive_fase645.sh`.
