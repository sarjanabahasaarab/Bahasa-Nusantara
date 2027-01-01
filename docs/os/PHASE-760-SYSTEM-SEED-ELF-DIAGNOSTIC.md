# Phase 760 — Native system-seed validation diagnostics

## Finding

The Phase 759 serial diagnostic identified the initramfs probe return value
`-9`, which means the archive was found, reserved, resolved, and mounted,
but `nus_system_seed_validate()` rejected the system seed.

The seed validator has distinct result codes, including metadata, directory,
file, locale, and ELF64 `/init` validation failures. The previous boot probe
collapsed every one of these into `-9`.

## Change

Preserve the detailed seed validator result in the probe return value as
`-100 - seed_result`. The boot serial diagnostic prints that result unchanged.
This makes the next QEMU log distinguish the failing contract without
weakening any validation.

## Validation boundary

Diagnostic-only. It does not bypass the seed contract or claim that `/init`
has been loaded or executed.
