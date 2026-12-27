# Phase 643 — VirtIO PCI_CFG read-only discovery

The VirtIO PCI vendor capability type 5 (PCI_CFG) is a mutable selector window. Its `bar`, `offset`, and `length` fields are programmed by the driver for each access; a reset device may expose a zero length before the driver selects a BAR access. These fields are not a ready-to-map BAR region during read-only discovery.

The parser now requires the complete 20-byte PCI_CFG capability structure but does not validate or publish its initial selector values as a mapped region. It records the capability type with zeroed BAR/offset/length fields. The common, notify, ISR and device-specific region capabilities retain strict BAR index, non-zero length and overflow validation. No PCI config writes, BAR mapping, bus mastering, DMA, or device I/O are introduced.

Tests cover a reset PCI_CFG selector with an unprogrammed BAR value, maximal offset and zero length, and reject a truncated PCI_CFG capability. Existing common/notify validation and malformed-list tests remain in place.

This corrects the parser's treatment of the mutable PCI_CFG selector. The QEMU boot workflow must still confirm that this was the source of the observed discovery failure; the change does not weaken validation of the actual mapped VirtIO regions. See the VirtIO PCI specification's PCI configuration access capability section.
