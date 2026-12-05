# Phase 201 — Per-CPU GICv3 secondary initialization

## Scope
Provide a bounded helper for a secondary PE to locate its GIC Redistributor by
MPIDR affinity, wake that Redistributor, and enable its local GIC CPU interface.

## Safety
- Distributor state is supplied by the already initialized primary instance.
- A separate output GIC context is assembled for the secondary PE; shared
  primary context is not mutated.
- Redistributor discovery and wake are bounded by the supplied region and
  existing driver's poll limit.
- Output context is committed only after all initialization steps succeed.
- A failed lookup/wake does not modify caller output.

## Not claimed
This helper does not start a CPU, install exception vectors, configure an IRQ
handler, enable individual SGIs, attach a scheduler, or prove cross-CPU IPI
delivery. Caller must invoke it from the target PE after the MMIO region is
mapped as Device memory and the distributor is ready.

## Validation
Strict-C11 host tests mock the Redistributor TYPER/WAKER and CPU interface
register callbacks. They check successful local initialization, affinity
mismatch, and invalid arguments.
