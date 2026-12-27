# Phase 646 — link the newc parser into the native x86_64 payload

The Phase 644 freestanding C parser was compiled with the strict freestanding flags and linked into the native x86_64 payload. This phase established symbol presence only.

## Updated runtime boundary

Phase 651 now consumes the named Multiboot2 seed module in the native boot callback, reserves its complete physical page range before other PMM allocation probes, resolves it through the bounded direct map, and invokes the parser. The Phase 646 workflow therefore verifies that the parser remains linked and that the later runtime call path remains wired.

The archive is still metadata-only: no root VFS is mounted and no `/init` process is launched. See [Phase 651 — Native Initramfs Boot Integration](PHASE-651-NATIVE-INITRAMFS-BOOT-INTEGRATION.md). Symbol presence and parser invocation are not proof of a complete initramfs operating environment.
