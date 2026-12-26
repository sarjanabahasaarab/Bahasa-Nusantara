# Phase 644 — VirtIO Block to generic block-device adapter

## Objective

Bridge the existing x86-64 modern VirtIO Block DMA request/completion machinery
to the generic `nus_block_device` contract consumed by GPT and NUSFS.

## Design

The new `nus_virtio_blk_block_device` adapter exposes a 512-byte-sector
`nus_block_device` while using caller-owned queue, descriptor pool, DMA header,
DMA data bounce buffer and DMA status memory. It serializes one request at a
time and provides blocking read, write and durable flush callbacks.

- READ: submit a DMA-backed request, validate and reclaim completion, then copy
  the completed bounce buffer to the caller.
- WRITE: copy caller data to the DMA bounce buffer before publishing the
  request, then wait for a validated completion.
- FLUSH: require the negotiated `VIRTIO_BLK_F_FLUSH` feature and submit the
  existing VirtIO FLUSH request through the same bounded completion path.
- Range and transfer-size validation happen before queue submission.
- A failed initial notification gets one explicit doorbell retry.

## Failure handling

The adapter is deliberately fail-closed. A timeout, failed completion
synchronization or unrecoverable notification failure may leave a request
visible to the device. In that state the adapter becomes `FAULTED`, refuses
new I/O and retains every DMA allocation and descriptor. This API does not
pretend that a timeout cancels hardware DMA.

Recovery must be performed by the platform layer: stop the device, disable PCI
bus mastering, reset and verify the device, synchronize interrupt delivery,
then reinitialize queue and descriptor ownership through the existing
quiesced-reinitialization contract. Only after DMA quiescence may the old
buffers be released or reused.

Calls must be serialized by the caller. This first adapter is not an SMP lock
or interrupt-safe multi-queue implementation.

## Tests

The native fake-device test exercises:

- READ through DMA bounce buffer and copy-back after completion.
- WRITE copy-in before device notification.
- Negotiated FLUSH request and completion.
- Notification failure followed by successful explicit retry.
- Generic block range rejection before DMA submission.
- Timeout leaves one outstanding request, marks the adapter faulted and
  refuses subsequent I/O.

Run:

```sh
bash pengujian/os/uji_virtio_block_device_adapter_fase644.sh
```

## Scope boundary

This phase creates a tested adapter over already initialized VirtIO queue,
DMA and PCI callback contracts. It does not itself enumerate a VirtIO PCI
function, map BAR capabilities, allocate/map DMA from the kernel PMM, enable
PCI bus mastering, activate interrupts, or mount the root filesystem during
the boot path. Those hardware/boot integrations remain next milestones.
