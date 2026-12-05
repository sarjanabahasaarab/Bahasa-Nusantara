# Phase 204 — Secondary CPU launch coordinator

## Purpose

Connect the validated Phase 203 FDT boot plan with the Phase 202 caller-owned
per-CPU resource preparation and the Phase 203 PSCI batch-start contract.

## API

`nusantara_arm64_secondary_cpu_launch()` accepts:

- The FDT-derived plan, including its PSCI HVC/SMC conduit and CPU count.
- One discovered CPU candidate and one caller-owned resource bundle per CPU.
- Platform-supplied physical descriptor/entry addresses and publication callbacks.
- Caller-owned request scratch storage, PSCI transport, and bounded poll limit.

The coordinator validates the complete physical binding list before it
prepares any per-CPU descriptor. It then delegates storage preflight and
resource preparation to Phase 202, stages start requests, and delegates
sequential release/wait behavior to the Phase 203 batch starter.

## Result semantics

- `prepared_count`: resources successfully prepared before startup.
- `accepted_count`: CPUs for which PSCI returned success, including CPUs
  whose subsequent bounded ONLINE wait timed out.
- `online_count`: CPUs whose bootstrap published ONLINE.
- `failed_index`: first failed request, or `SIZE_MAX` on success.
- `batch_status`: underlying Phase 203 batch result.

If startup fails after one or more CPUs have been released, those CPUs cannot
be rolled back safely. Their descriptors and stacks must remain allocated and
must not be reused.

## Safety boundaries

- No dynamic allocation.
- No guessed virtual-to-physical translation.
- Descriptor addresses are unique and 64-byte aligned; entry addresses are
  4-byte aligned and may be shared by all secondary CPUs.
- Platform publication callbacks own cache clean/barrier semantics.
- No GIC MMIO mapping/access or GIC CPU-interface initialization.
- No interrupt routing or scheduler activation.
- Bootstrap ONLINE is not equivalent to full SMP readiness.

## Validation

The Phase 204 workflow compiles with strict C11 warnings-as-errors and runs a
host contract test using a mock PSCI transport. The test verifies that invalid
bindings are rejected before any resource slot is changed, then verifies the
successful two-CPU preparation and ONLINE bootstrap path. This does not
substitute for AArch64 hardware or QEMU SMP boot validation.
