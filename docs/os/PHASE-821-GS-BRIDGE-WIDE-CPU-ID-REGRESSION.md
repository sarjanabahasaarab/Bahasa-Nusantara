# Phase 821 — Cover oversized GS logical CPU identifiers

## Temuan

The GS syscall bridge stores the ABI CPU identifier as a 64-bit value, while the scheduler's claimed owner identifier is a 32-bit logical CPU field. The bridge already rejects values above UINT32_MAX before narrowing the identifier, but the existing regression covered a representable CPU-1 versus CPU-0 mismatch rather than the narrowing boundary itself.

## Perubahan

- Extend the existing GS dispatch bridge regression with a CPU identifier of 2^32.
- Construct a valid GS ABI and extended CPU-local state that agree on that 64-bit identifier.
- Claim the scheduler for logical CPU 0 and verify the bridge returns CPU_OWNERSHIP_MISMATCH.
- Verify the rejection occurs before syscall state mutation: phase remains IDLE and generation is unchanged.

## Batas validasi

This is regression coverage for an existing fail-closed guard; it does not change runtime behavior or establish SMP safety. It does not add AP startup, per-CPU scheduler instances, interrupt/preemption exclusion, assembly syscall entry, CR3 switching, or Ring-3 launch. CI and local execution results must be checked separately; no test pass or ISO boot is claimed here.
