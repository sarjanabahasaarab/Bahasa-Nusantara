# Phase 761 — System seed boot-status marker case

## Root cause

The Phase 760 QEMU diagnostic returned `-106`, which decodes to
`-100 - NUS_SYSTEM_SEED_CONTENT_INVALID`. The seed validator checks the
case-sensitive byte sequence `native init ELF64 disiapkan` in
`/usr/share/nusantara/boot-status.txt`.

The shipped seed contained `Native init ELF64 disiapkan` with an uppercase
initial letter. The semantic text was equivalent for a human reader but did
not satisfy the byte-exact contract.

## Fix

- Change the seed marker to the exact lowercase sequence required by the
  validator.
- Update the Phase 692 hosted fixture to contain the same marker.
- Keep the validator strict and case-sensitive; do not weaken the contract.

## Validation boundary

The next CI run must verify the Phase 692 contract and rebuild/reboot the PC
image. This fix does not claim a successful QEMU boot or /init execution.
