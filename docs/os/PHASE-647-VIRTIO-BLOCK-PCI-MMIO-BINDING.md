# Phase 647 — VirtIO Block PCI BAR and MMIO binding

## Scope

Bind one Phase 646 modern VirtIO Block candidate's parsed capability set to trusted, firmware-assigned PCI BAR resources. Map the common_cfg, device_cfg and notify subranges, then bind stable callback contexts for common configuration, capacity reads and queue notifications.

## Safety boundary

- Requires PCI Memory Space Enable to have been set by the PCI resource manager.
- Does not probe or resize BARs; resource sizes are supplied by the trusted platform resource manager.
- Does not enable PCI Bus Mastering.
- Does not allocate DMA, negotiate features, configure/enable queues, ring doorbells or issue disk I/O.
- The platform mapper must return stable UC/device mappings and owns their lifetime. The generic mapping callback has no unmap operation, so any partial successful mapping remains platform-owned if a later bind step fails.

## Validation

The host contract test covers three capability mappings across two BARs, capacity reading through the bound device_cfg, persistent notify callback construction, mapping failure cleanup of the binding object, and alias rejection.

## Next

Phase 648 supplies a real x86_64 PMM-backed DMA allocator and a kernel-safe virtual alias resolver. PCI Bus Mastering remains disabled until all DMA buffers, queues and callback contexts are stable and validated.
