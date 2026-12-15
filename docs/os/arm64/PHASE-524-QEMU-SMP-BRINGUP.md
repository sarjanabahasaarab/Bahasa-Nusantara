# Phase 524 — Real QEMU ARM64 SMP bring-up smoke test

This phase adds an isolated bare-metal AArch64 test image, separate from the production kernel image. QEMU starts two Cortex-A57 CPUs. The primary prepares the per-CPU descriptor and stack, publishes the descriptor to the point of coherency, then requests PSCI CPU_ON for affinity 1. The existing secondary entry assembly switches to the private stack and invokes the production secondary bootstrap. The primary waits for the acquire-loaded ONLINE state.

## Runtime failure investigation

The first runtime attempt compiled and linked successfully, and the primary CPU printed NUSANTARA_ARM64_SMP_PRIMARY_ONLINE, but no secondary ONLINE marker appeared before the QEMU timeout. The test therefore failed and did not prove SMP.

A test-only build define, NUSANTARA_ARM64_SMP_ENTRY_DIAGNOSTIC, enables a UART breadcrumb immediately after the secondary assembly trampoline has validated the handoff and entered the C bootstrap. The marker is emitted by the test harness through a shared atomic UART writer, not by raw assembly writes, so it cannot interleave byte-by-byte with primary diagnostics. The Phase 524 workflow requires NUSANTARA_SMP_ENTRY_REACHED. This separates two failure classes:
- Breadcrumb absent: PSCI did not transfer control to the requested entry, or the entry address/conduit/platform contract is wrong.
- Breadcrumb present but ONLINE absent: inspect descriptor visibility, stack handoff, secondary bootstrap, and per-CPU validation.

The diagnostic callback is compiled only into the isolated Phase 524 test image; normal production builds do not reference it.

## What a passing run proves

- QEMU launched a two-vCPU AArch64 machine.
- The primary executed PSCI CPU_ON through the configured SMC conduit.
- The secondary reached the real secondary-entry.S trampoline.
- The secondary bootstrap validated its descriptor, installed its own TPIDR_EL1 per-CPU pointer, and published ONLINE.
- The primary observed ONLINE through the shared descriptor.

## Explicit limits

This is not yet production SMP activation. It does not initialize each secondary GIC redistributor/CPU interface, enable per-CPU interrupt routing, start a scheduler on the secondary, or run concurrent userspace workloads. The production boot-main.c path remains single-core until a separately reviewed integration phase connects FDT discovery, resource allocation, PSCI launch, GIC initialization, and scheduler readiness.

CI must pass before this smoke test is treated as evidence. The test uses QEMU's virtual platform and does not replace physical hardware validation.
## Target affinity guard

The QEMU smoke test reads `MPIDR_EL1` on the primary and compares the Aff3:Aff0 affinity fields against the requested secondary target before calling PSCI. It fails early if the target resolves to the currently executing PE, preventing a misleading self-launch test. This guard validates the requested topology assumption; it does not itself prove firmware accepted the launch.

## QEMU PSCI conduit correction

The QEMU `virt` machine is launched with virtualization extensions enabled and the primary explicitly transitions from EL2 to EL1. QEMU's `virt` platform selects SMC as the PSCI conduit when the guest has EL2. The smoke test therefore uses `NUSANTARA_ARM64_PSCI_CONDUIT_SMC`; using HVC here traps to EL2 without a PSCI firmware handler and the observed run stops before the post-CPU_ON marker. This is a test-platform contract, not a change to production FDT-driven conduit selection.
