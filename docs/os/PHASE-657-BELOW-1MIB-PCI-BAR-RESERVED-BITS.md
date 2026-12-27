# Phase 657 — reserved-bit validation for below-1-MiB PCI BARs

## Finding

The Phase 656 BAR sizing path correctly calculated the 20-bit address field for memory BARs with the below-1-MiB type, but it masked off bits 31:20 without rejecting them. A malformed sizing mask or an invalid programmed BAR could therefore be accepted after silently discarding reserved bits.

## Change

- Reject a below-1-MiB BAR when bits 31:20 of its programmed low dword are nonzero.
- Reject a sizing mask when bits 31:20 are nonzero.
- Keep the existing fail-closed error code for malformed/unsupported BAR layouts.
- Preserve the existing restoration order, command-register policy, and lock scope.

## Regression coverage

The Phase 656 host contract test now additionally checks:
- A sizing mask with reserved upper bits is rejected.
- A programmed below-1-MiB BAR with reserved upper bits is rejected.
- The original BAR value is retained in both negative cases.
- Memory Space Enable is restored, Bus Master remains disabled, and the PCI config lock is released.

## Scope

This is validation hardening only. It does not assign BAR addresses, map device MMIO, activate a device, authorize DMA, or prove hardware behavior beyond the host model.
