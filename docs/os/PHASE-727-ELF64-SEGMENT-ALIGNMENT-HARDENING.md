# Phase 727 — ELF64 segment alignment hardening

Phase 727 tightens the Phase 726 native user-image parser.

- Validate PT_LOAD p_align: values 0 and 1 are accepted; larger values must be powers of two.
- Validate p_vaddr and p_offset congruence modulo p_align.
- Keep all segment metadata validation before the transactional backend begins.
- Extend the loader contract test with non-power-of-two and incongruent alignment cases.

The loader remains a reusable module; kernel PMM/page-table integration and IRETQ launch are not claimed by this phase.
