# Phase 654 — MMIO VA Manager to PCI Mapping Adapter

## Purpose

Phase 652 introduced a generation-safe virtual-address reservation manager. Phase 653 added exact ownership tokens to the generic PCI MMIO mapping lifecycle. Phase 654 connects those contracts.

## Adapter behavior

- Reserves VA ranges through `nus_mmio_va_reserve`.
- Carries the reservation generation as the PCI mapping ownership token.
- Uses an internal atomic spin lock for its handle table; it never holds that lock while calling the manager, avoiding lock-order inversion.
- Releases only the exact live manager handle matching base, size, slot and generation.
- Delegates page-table installation/removal to platform-supplied callbacks.
- Supports safe address reuse while rejecting stale release tokens.

## Platform responsibilities

The platform must initialize the manager with a verified canonical arena that excludes the kernel image, stacks, direct map, firmware/runtime mappings, and all other virtual owners. It must supply page-table callbacks with device-memory cache attributes and synchronous TLB invalidation appropriate to the active CPU topology.

This phase does not choose a kernel VA arena, install mappings at boot, enable PCI bus mastering, negotiate VirtIO features, or perform disk I/O.

## Validation

The host test creates and destroys a PCI MMIO mapping, reuses the same VA and size with a new generation, and proves the stale generation cannot release the replacement reservation.
