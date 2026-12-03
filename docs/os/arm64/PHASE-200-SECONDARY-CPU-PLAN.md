# Phase 200 — Bounded ARM64 secondary CPU plan

## Purpose
Convert parsed CPU topology and discovered PSCI conduit into an explicit,
bounded list of eligible secondary CPU MPIDRs.

## Safety properties
- The boot CPU must be present in the topology and is never returned.
- Disabled CPUs and CPUs without enable-method = "psci" are skipped.
- Only HVC or SMC conduits are accepted.
- Capacity is checked before writing; failure leaves output untouched and
  reports a count of zero.
- A zero-candidate plan is valid for a single-CPU configuration.

## Deliberate non-goals
This phase does not allocate stacks or handoff descriptors, translate physical
addresses, invoke PSCI CPU_ON, publish ONLINE, initialize GIC/SGIs, or schedule
tasks. A candidate is not an online CPU. Boot integration remains gated on
platform-owned resources, cache-coherent descriptor publication, secondary
exception/GIC initialization, and real QEMU SMP validation.

## Validation
Strict-C11 host tests cover filtering, boot CPU exclusion, missing boot CPU,
invalid conduit, duplicate/malformed topology records, capacity failure without partial output, and count-only query.
