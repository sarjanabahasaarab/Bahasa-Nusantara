# Phase 808 — Complete Ring-3 initial stack range validation

## Defect found

The previous user-entry preparation checked only the last element of the
stack-page bitmap. That is not equivalent to checking the pages containing the
initial user stack data: the stack top is exclusive, and a stack top aligned
to a page boundary means the page beginning at that top is not touched.

For the current initial layouts:
- the legacy return slot occupies 8 bytes at `RSP`;
- the System V initial process payload occupies 48 bytes at `RSP`.

The old last-page-only check could therefore accept an unmapped page containing
the actual stack payload, or reject a valid stack because the unused page above
the exclusive stack top was unmapped.

## Change

- Add a bounded range validator that checks every page intersecting
  `[address, address + length)`.
- Enforce stack ownership bounds, nonzero length, overflow safety, page bitmap
  capacity, and mapped state for every touched page.
- Validate the full 8-byte legacy return slot and full 48-byte System V
  bootstrap payload before publishing a Ring-3 entry context.
- Treat `stack_top` as exclusive; do not require the page starting at that
  address to be mapped.

## Regression coverage

The Phase 733 host test now verifies both sides of the page-boundary contract:
- an unmapped page containing the actual initial stack data is rejected;
- an unmapped page beginning exactly at the exclusive stack top does not cause
  a false rejection.

## Scope and limitations

This is a memory-range preflight correction only. It does not activate CR3,
TSS, GS_BASE, SYSCALL/SYSRETQ, IRETQ, scheduler task publication, or the
initramfs `/init` process. Those remain separate runtime integration work and
must be proven by QEMU execution before being called complete.
