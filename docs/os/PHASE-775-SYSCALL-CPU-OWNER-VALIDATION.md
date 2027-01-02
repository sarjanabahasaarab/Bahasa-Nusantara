# Phase 775 — Validate syscall CPU ownership

## Finding

The Phase 774 bridge verified the CPU-local state magic and phase, then matched task and process identity against the scheduler. It did not verify that the CPU-local `cpu_id` matched the scheduler's claimed owner CPU. A valid state object presented from the wrong CPU could therefore pass the identity checks if the caller violated the single-owner contract.

## Change

The bridge now rejects CPU IDs outside the scheduler's 32-bit owner field and requires `nusantara_os_scheduler_owner_matches()` before resolving or dispatching the syscall. The regression fixture claims CPU 0 as scheduler owner, verifies normal dispatch, and then verifies that a CPU-local state claiming CPU 1 is rejected without advancing the syscall phase.

## Boundary

This check validates declared scheduler ownership; it is not a hardware APIC-ID read and does not itself disable preemption or migration. The syscall caller must still execute on the owning CPU under the documented serialization contract.

## Validation

The Phase 711 dispatcher workflow is expected to run the expanded regression and dependent native build checks. No pass is claimed before CI completion.
