# Phase 202 — FDT discovery for ARM GICv3

## Scope
Parse one enabled Device Tree node with compatible `arm,gic-v3` and extract
its physical Distributor (GICD) and Redistributor (GICR) register extents.
The parser uses the parent node's address/size cell widths and supports one-
or two-cell values.

## Safety contract
- Validate the FDT v17 header and every structure/string span before reading.
- Bound tree depth, region count, and caller-provided output capacity.
- Require aligned, non-overflowing physical extents and minimum GICD/GICR sizes.
- If `reg-names` exists, require tuple zero to be `GICD` and the remaining
  entries to be `GICR`; optional `#redistributor-regions` must agree.
- Distinguish a valid FDT with no GICv3 node from malformed/unsafe metadata.
- Do not map MMIO, wake a Redistributor, mutate the interrupt controller, or
  assume a particular QEMU physical address.

## Validation
Strict C11 host tests cover valid named and positional tuples, absent and
disabled nodes, malformed tuple lengths, insufficient output capacity, invalid
physical alignment, and a malformed FDT header. Passing host tests is not hardware validation.
