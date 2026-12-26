# Phase 651 — VirtIO PCI BAR mapping owner

## Objective
Connect the existing read-only PCI BAR decoder, trusted BAR range validator and retryable MMIO mapping transaction into one persistent owner for a modern VirtIO Block function.

## Implementation
- Validate the capability set contains exactly one common_cfg, device_cfg and notify capability.
- Determine the unique BAR indices used by those capabilities.
- Read firmware-programmed BAR bases without writing BAR registers.
- Require the platform to supply authoritative BAR sizes; reject missing, undersized, non-page-sized or invalid resources.
- Validate the physical address range against the x86_64 physical address width.
- Reject overlapping BAR physical ranges.
- Map each referenced BAR exactly once and retain the mapping transaction for the lifetime of the device binding.
- Resolve capability MMIO subranges to stable virtual aliases inside the owned BAR mappings.
- Preserve mapping ownership after failed rollback and permit cleanup retry.

## Safety boundary
This phase does not probe BAR sizes by writing all ones, assign BARs, enable PCI Memory Space or Bus Master, allocate DMA, negotiate VirtIO features, activate queues or issue disk I/O. The mapping operations are supplied by the platform; the x86 page-table backend and VA reservation policy remain responsible for UC/device attributes, conflict-free virtual ranges and synchronous TLB invalidation. The caller must stop all MMIO users before destroying the owner.

## Validation
The strict C11 host workflow covers:
- one 32-bit BAR shared by common_cfg and device_cfg;
- a separate 64-bit BAR for notify;
- single mapping per referenced BAR and stable capability aliases;
- rejection of capability subranges outside the trusted BAR size;
- rejection of a capability that points to the upper half of a 64-bit BAR;
- cleanup of earlier mappings when a later BAR mapping fails;
- retention and retry of a mapping whose rollback initially fails.

Mock callbacks validate the transaction contract but are not evidence of QEMU or physical-device MMIO behavior.

## Next
The next integration phase must provide the kernel-owned virtual-address reservation and live x86 page-table backend for these BAR owners. Only after that can the driver safely negotiate features, allocate queue DMA memory, activate a queue and test real block I/O.
