# Phase 173 — MMU activation preflight gate

This phase adds a read-only gate between page-table construction and any
future call to `nusantara_arm64_mmu_enable_el1()`.

It verifies:
- caller-required identity-map roles are present;
- the root physical page lies inside the identity-mapped PAGE_TABLES region;
- every 4 KiB leaf maps the expected physical page and MAIR AttrIdx;
- kernel image execute policy is retained, while other roles are PXN+UXN.

It deliberately does not write system registers, install TTBR0, or enable the
MMU. The caller still owns architectural prerequisites not represented in this
manifest (exception vectors, exception stack, code executing immediately after
the transition, DMA buffers, and all MMIO accessed afterwards). Passing this
host contract test is not evidence of successful QEMU or hardware activation.
