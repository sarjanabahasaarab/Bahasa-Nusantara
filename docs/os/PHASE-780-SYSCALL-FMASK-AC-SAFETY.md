# Phase 780 — Mask AC on hardware SYSCALL entry

## Finding

The native CPU-local capture policy now rejects user AC (Phase 779), but the bootstrap encoder's IA32_FMASK value previously masked IF only. IA32_FMASK must also clear AC before the CPU enters the kernel through SYSCALL, so kernel code does not inherit the user AC state.

## Change

The bootstrap encoder now writes 0x00040200 to IA32_FMASK, masking IF (bit 9) and AC (bit 18). This is an entry-time safeguard and complements the C-side validation.

## Boundary

This does not claim that SMAP is enabled. It ensures AC is cleared on this SYSCALL path. Enabling SMAP still requires CPUID feature detection, CR4.SMAP setup, and carefully scoped STAC/CLAC around fault-safe user-copy operations. Other interrupt/exception entry paths require their own AC policy.
