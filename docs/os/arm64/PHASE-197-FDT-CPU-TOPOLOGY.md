# ARM64 Phase 197 — FDT CPU topology enumeration

## Objective

Read the firmware-provided CPU topology from the direct children of the FDT
`/cpus` node. This phase is a bounded parser only: it does not invoke PSCI,
bring a secondary CPU online, configure GIC, or start a scheduler.

## Contract

- Caller supplies a fixed output array; no allocation is performed.
- Only direct children of `/cpus` with `device_type = "cpu"` are returned.
- CPU `reg` is decoded using `/cpus/#address-cells`; one or two cells are
  accepted, and the reg length must match exactly.
- Missing `status` means enabled; `okay` and `ok` are enabled. Other values
  are returned as disabled.
- `enable-method = "psci"` is reported as a capability flag, not proof that
  PSCI is available or that CPU_ON succeeded.
- Duplicate MPIDRs, malformed properties, missing reg, invalid FDT layout,
  and output-capacity exhaustion fail the whole parse and reset the count.
- Output order follows FDT node order.

## Explicit non-goals

This result is topology metadata only. It must not be interpreted as CPU
readiness, GIC interface readiness, scheduler ownership, or task execution.
Those remain separate boot and runtime acceptance gates under issues #300
and #301.
