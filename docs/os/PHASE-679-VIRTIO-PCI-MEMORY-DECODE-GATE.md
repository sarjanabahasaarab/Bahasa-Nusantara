# Phase 679 — Guarded VirtIO PCI Memory Space enable

## Purpose

Earlier phases can discover a modern VirtIO Block function, validate its firmware-assigned BAR resources, create persistent BAR mappings, and bind the common, device and notify capability callbacks. This phase adds the missing ordering gate before enabling PCI Memory Space decoding.

## Contract

`nus_virtio_blk_enable_memory_decode()` first re-reads the PCI function identity and requires the modern VirtIO Block vendor/device pair. It then requires:
- a successfully initialized, non-faulted BAR/MMIO owner with at least one owned mapping;
- a successfully initialized PCI binding;
- non-null common_cfg, device_cfg and notify mappings;
- the common configuration, device configuration and notify callbacks.

Only after these checks does it call the existing PCI configuration routine that enables Memory Space and verifies readback.

## Safety boundary

- It never enables PCI Bus Master.
- It does not allocate DMA, negotiate features, configure queues, activate interrupts, or issue disk I/O.
- The caller must serialize lifecycle changes and prevent concurrent mapping teardown.
- The existing PCI configuration transport must provide safe serialization.
- A successful return proves only that Memory Space Enable readback succeeded; it is not proof of working device I/O.

## Regression

The strict C11 fixture verifies the success path, preservation of PCI I/O enable, Bus Master remaining disabled, rejection of a faulted mapping owner before writes, and rejection of a mismatched PCI identity.

Run:

```sh
bash pengujian/os/uji_virtio_block_pci_decode_fase679.sh
```
