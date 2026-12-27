# Phase 680 — VirtIO PCI decode compiler regression repair

## Root cause

Phase 679 declared `nus_virtio_blk_enable_memory_decode()` with the named enum return type `nus_virtio_pci_decode_result`, but its implementation defined the function with return type `int`. The repository's strict host contract build enables `-Werror`, so GCC correctly rejected the enum/integer mismatch.

## Repair

The implementation now uses the exact declared return type. No runtime behavior or PCI command-register semantics are changed.

## Safety and scope

The Phase 679 gate still verifies the PCI identity and stable non-faulted MMIO binding before enabling Memory Space. It does not enable Bus Master, allocate DMA, configure queues, set DRIVER_OK, or perform disk I/O.

## Validation

The Phase 679 workflow compiles the implementation and regression fixture with strict C11 warnings promoted to errors, then runs the host contract tests. This corrective PR must pass that workflow before the repair is considered validated.
