# ARM64 Phase 199 — PSCI conduit discovery from FDT

## Objective
Read the root-level `/psci` node and discover whether firmware advertises a
supported PSCI compatible and whether its calling conduit is HVC or SMC.

## Contract
- Accepts supported compatible strings `arm,psci-1.1`, `arm,psci-1.0`,
  and `arm,psci-0.2` in the compatible string list.
- Requires `method = "hvc"` or `method = "smc"`.
- Honors a disabled `status` property.
- Rejects duplicate target nodes/properties, malformed FDT structure, and
  unterminated property names or compatible strings.
- Performs no firmware calls and does not start a CPU.

## Boundary
Discovery is not a PSCI VERSION negotiation and not proof that CPU_ON succeeds.
Platform boot must still perform explicit firmware result handling and wait
for the secondary bootstrap state before declaring a CPU online.
