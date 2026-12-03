# Phase 172 — Apply boot identity-map manifest

Phase 172 adds a bounded routine that translates a validated Phase 167/171
identity-map manifest into 4 KiB EL1 leaf mappings.

## Behavior

- Validates identity VA=PA ranges, page alignment, 40-bit PA and 48-bit VA bounds.
- Rejects duplicate roles, overlapping ranges, malformed lengths, and unsupported
  memory attributes before writing mappings.
- Preflights every destination leaf and refuses to overwrite an existing mapping.
- Maps normal memory with MAIR AttrIdx 0; kernel image pages are executable,
  other normal ranges are execute-never.
- Maps UART with MAIR AttrIdx 1 Device-nGnRE and both PXN/UXN.
- Uses the existing page-table allocator callback; no physical address is cast
  to a pointer by this module.

## Explicit limitations

A page-table allocation failure during application can leave earlier leaf PTEs
installed. The caller must discard/rebuild the root page tables before retrying.
This phase does not install TTBR0, program MAIR/TCR/SCTLR, perform cache
maintenance, activate the MMU, or connect the operation to production boot.
A host contract test does not establish successful QEMU or hardware boot.
