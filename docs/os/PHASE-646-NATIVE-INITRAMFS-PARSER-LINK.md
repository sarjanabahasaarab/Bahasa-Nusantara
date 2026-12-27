# Phase 646 — link the newc parser into the native x86_64 payload

The Phase 644 freestanding C parser is now compiled with the same strict freestanding flags as the native x86_64 components and linked into the kernel's native payload. The build requires the `nus_initramfs_newc_walk` symbol to be present and records the parser's link status in the native build manifest.

## Runtime boundary

This is link-time integration only. The Multiboot2 bootstrap still does not catalog a module named `nusantara-system-seed`, pass its bounded memory slice to the parser, reserve that module as an explicit native boot reservation, or construct a mounted root namespace. The build manifest explicitly records that the parser is not yet invoked at runtime.

Next steps are bounded Multiboot2 module capture, physical-memory reservation, native parser invocation, and a kernel-owned initial namespace. Do not treat symbol presence as proof of runtime initramfs support.
