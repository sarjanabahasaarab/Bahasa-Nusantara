# Phase 624 — ELF64 transactional load and populate

Phase 623 validates ELF64 x86-64 ET_EXEC images before any mapping. Phase 624 adds `ELF64UserLoader.loadAndPopulate`, which requires a kernel-supplied physical-memory writer callback.

The loader:
1. Runs the complete ELF preflight.
2. Rejects target pages that are already mapped and rejects segments sharing a virtual page, avoiding ambiguous page permissions.
3. Allocates all required frames before publishing process regions.
4. Zeroes every allocated page before copying file-backed PT_LOAD bytes, initializing BSS and avoiding stale-RAM disclosure.
5. Publishes region metadata only after all physical writes succeed.
6. Rolls back every page and region created by the transaction if allocation or writing fails.

The callback must write to the actual physical frames backing the address space. A host test callback proves call ordering and rollback behavior, but is not a physical-memory implementation. The older `load()` API remains for compatibility and only establishes mappings; it must not be treated as proof that file bytes have been populated.

Still required for a production kernel: a hardware-backed physical writer, real page-table installation, TLB invalidation/shootdown, kernel stack and user stack setup, syscall/interrupt entry, scheduler context switch, and a tested Ring 3 transition. This phase does not claim the OS can yet execute the loaded program on physical hardware.

CI: `.github/workflows/phase624-elf64-transactional-loader.yml`.
