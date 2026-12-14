# Phase 524 — Real QEMU ARM64 SMP bring-up smoke test

This phase adds an isolated bare-metal AArch64 test image, separate from the
production kernel image. QEMU starts two Cortex-A57 CPUs. The primary CPU
prepares the existing per-CPU descriptor and stack, publishes the descriptor
to the point of coherency, then requests PSCI CPU_ON for affinity 1. The
existing secondary entry assembly switches to the private stack and invokes
the production secondary bootstrap. The primary waits for the acquire-loaded
ONLINE state before printing the two-CPU success sentinel.

## Validation correction

The first CI attempt failed at compile time because the test stored the return
value of `nusantara_arm64_secondary_wait_online()` in the distinct
`nusantara_arm64_secondary_start_wait_status_t` enum. The test now uses the
function's declared `nusantara_arm64_secondary_wait_status_t` return type.
This is a type-correctness fix in the test harness; it is not evidence that
QEMU boot or SMP behavior has passed. A fresh CI run must compile and execute
before any runtime claim is made.

## What a passing run proves

- QEMU launched a two-vCPU AArch64 machine.
- The primary executed PSCI CPU_ON through the configured HVC conduit.
- The secondary reached the real `secondary-entry.S` trampoline.
- The secondary bootstrap validated its descriptor, installed its own
  TPIDR_EL1 per-CPU pointer, and published ONLINE.
- The primary observed ONLINE through the shared descriptor.

## Explicit limits

This is not yet production SMP activation. It does not initialize each
secondary GIC redistributor/CPU interface, enable per-CPU interrupt routing,
start a scheduler on the secondary, or run concurrent userspace workloads.
The production `boot-main.c` path remains single-core until a separately
reviewed integration phase connects FDT discovery, resource allocation,
PSCI launch, GIC initialization, and scheduler readiness.

CI must pass before this smoke test is treated as evidence. The test uses
QEMU's virtual platform and does not replace physical hardware validation.
