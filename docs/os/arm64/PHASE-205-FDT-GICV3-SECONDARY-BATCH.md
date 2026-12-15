# Phase 205 — FDT multi-region GICv3 secondary batch

## Motivation

The FDT GICv3 parser returns all GICR regions belonging to the enabled
controller node. The existing secondary batch initializer accepts one region.
This coordinator closes that integration gap without changing the existing
single-region API.

## Behavior

- Validates the complete region array before dispatching any secondary CPU.
- Searches the discovered regions in FDT order for each CPU's full MPIDR
  affinity.
- Advances to the next region only when a region reports
  `REDISTRIBUTOR_NOT_FOUND`.
- Propagates truncated-region and other hardware/initialization errors.
- Reuses the existing batch preflight, bounded wake sequence, CPU-interface
  initialization, and completed-prefix reporting.

## Safety boundaries

The caller supplies the parsed FDT region array and the already initialized
primary GIC distributor state. The platform dispatcher must execute the
operation synchronously on the target CPU. This phase does not initialize the
shared distributor, create an IPI dispatcher, install interrupt handlers, or
start the scheduler.

## Validation

The Phase 205 host contract test uses two synthetic FDT redistributor regions.
The target affinity is absent from the first and present in the second. It
also verifies that an invalid later region is rejected before any CPU
dispatch occurs. This is a mocked contract test, not hardware/QEMU SMP proof.
