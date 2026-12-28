# Phase 682 — VirtIO Block DMA resource provisioning

## Scope

Adds a caller-owned provisioning object that acquires four disjoint DMA buffers (split queue, request header, bounce data, and status), initializes the split ring and descriptor ownership pool, then programs and reads back the selected modern VirtIO PCI queue.

## Ownership and failure behavior

- The caller supplies DMA allocation/release callbacks and retains ownership of the resource object and descriptor-owner array.
- Allocation and ring initialization failures before any device queue programming trigger reverse-order release.
- Once queue programming starts, a failure is ambiguous because the device may have observed an enabled queue. All buffers are retained and the resource object is marked FAULTED; they must not be reused or released until explicit device reset and DMA quiescence are established.
- All four buffers must be physically and virtually disjoint.
- Validation checks descriptor, available-structure and used-structure DMA base addresses against the actual split-ring layout.

## Safety boundary

This phase does not enable PCI Bus Master, ring a doorbell, set DRIVER_OK, install interrupts, submit requests, or perform disk I/O. The caller must keep Bus Master disabled throughout provisioning.

## Regression

The strict C11 fixture covers successful four-buffer provisioning and queue readback, reverse-order rollback when allocation fails before queue programming, and fail-closed DMA retention when post-enable readback is inconsistent.
