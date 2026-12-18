# Phase 579 — Ordered VirtIO PCI startup sequence

Phase 579 adds one bounded orchestration entry point that composes the
existing reset/driver handshake with the existing feature-negotiation contract.

## Sequence
1. Require the integration layer to assert that the device is quiesced.
2. Reset the device and verify status returns to zero.
3. Write and read back ACKNOWLEDGE, then DRIVER.
4. Negotiate the requested feature set and verify FEATURES_OK.
5. Return per-stage evidence and the accepted feature mask.

## Safety contract
Reset destroys queue state and in-flight device requests. The integration
layer must stop new submissions and drain or safely abandon outstanding
requests before calling this API. The quiescence argument is a caller
assertion, not hardware discovery or proof.

This routine does not discover the PCI function, map BARs, enable PCI Memory
Space or Bus Master bits, allocate/map DMA, configure queues, install a
completion path, or notify the device. It deliberately does not set DRIVER_OK.

## Host validation
The deterministic fake register-bank test covers successful ordering,
quiescence gating, unsupported required features, rejected FEATURES_OK, and
register I/O failure. It is a host contract test only, not QEMU, physical
hardware, DMA-coherency, or disk-persistence evidence.
