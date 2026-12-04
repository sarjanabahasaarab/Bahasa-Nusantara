# Phase 222 — ARM64 MMU boot readiness

## Delivered
- Adds an integration contract test using the production page-table pool, identity-manifest builder, PTE application routine, MMU activation preflight, and aggregate exception/transition preflight.
- Builds one manifest for kernel image, exception stack, DTB, UART MMIO, and the caller-reserved page-table pool.
- Applies the manifest through the software page-table mapper, then verifies root-table coverage, physical leaf addresses, MAIR attribute indices, execute-never permissions, vector coverage, exception-stack coverage, and transition-code coverage.
- Verifies that a missing required role and an uncovered transition-code range prevent readiness.
- Adds a strict C11 GitHub Actions job with warnings treated as errors.

## Required order before a real MMU transition
1. Reserve the page-table pool from PMM and initialize its backing storage.
2. Build the identity-map manifest from actual linker, stack, DTB, UART, and page-table-pool physical extents.
3. Initialize the root and page-table allocator.
4. Apply all identity mappings and reject partial application by discarding and rebuilding the root before retrying.
5. Run the MMU transition preflight with actual vector, exception-stack, and transition-code extents.
6. Only after a separate architecture-level review may the caller program VBAR_EL1/SP_EL1 and invoke the EL1 MMU control path.

## Explicit boundary
This phase does not call the MMU enable routine, does not alter boot-main.c, and does not claim a booted ARM64 kernel. The test uses a software-backed page-table pool with synthetic physical addresses. The current boot entry still needs a real linker/stack/DTB/page-table allocation handoff, exception-vector setup, and QEMU/device validation before MMU activation can be safely wired into native boot.
