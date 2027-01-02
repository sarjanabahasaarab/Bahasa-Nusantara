# Phase 816 — Enforce scheduler CPU ownership at GS syscall entry

## Temuan

The scheduler exposes an explicit single-owner claim through claim_owner, owner_claimed, and owner_matches. The GS syscall bridge previously validated the GS ABI and process/task identity but did not compare the GS logical CPU ID with the claimed scheduler owner. A valid GS block belonging to another CPU could therefore reach the C dispatcher while using a scheduler whose ownership had already been claimed elsewhere.

## Perbaikan

- When scheduler ownership is claimed, the GS bridge now requires the ABI CPU ID to fit the scheduler's 32-bit logical CPU field and match the claimed owner.
- A mismatch returns NUS_X86_64_GS_BRIDGE_CPU_OWNERSHIP_MISMATCH before mutating CPU-local syscall state or invoking the dispatcher.
- Legacy schedulers with no ownership claim retain the existing compatibility behavior; this check does not claim to make the scheduler SMP-safe.
- The Phase 711 regression fixture now creates a valid CPU-1 GS ABI against a scheduler claimed by CPU 0 and verifies rejection with the CPU-local state still IDLE and generation unchanged.

## Batas validasi

This enforces the scheduler's existing single-owner contract at the C GS bridge boundary. It does not provide per-CPU scheduler instances, AP startup, interrupt/preemption exclusion, assembly entry integration, CR3 switching, or complete SMP support. The regression script must pass in CI; no local executable test or ISO boot is claimed.
