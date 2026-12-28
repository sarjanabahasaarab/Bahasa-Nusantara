# Phase 681 — VirtIO Block PCI negotiated bring-up

## Ordered integration

This phase composes existing Phase 679 PCI Memory Space gating with Phase 579 device reset, ACKNOWLEDGE/DRIVER handshake and feature negotiation.

1. Revalidate the modern VirtIO Block PCI vendor/device identity and stable, non-faulted common/device/notify mappings.
2. Enable PCI Memory Space only (never Bus Master).
3. Require caller assertion that the device is quiesced.
4. Reset the device and verify status zero.
5. Perform ACKNOWLEDGE and DRIVER handshake with readback.
6. Negotiate the caller's explicitly supplied driver and required feature masks and verify FEATURES_OK.

## Explicitly not performed

No DMA buffers are allocated, no descriptor/available/used rings are configured, no Bus Master Enable is set, no DRIVER_OK is set, no interrupts are installed, and no block I/O is issued. The API intentionally stops before device DMA can begin. Failure after Memory Space enable leaves the function quiesced and mappings retained for explicit recovery.

## Regression

A strict C11 integration fixture uses fake PCI configuration transport and fake VirtIO common configuration. It verifies the full ordering, negotiated FLUSH feature, Memory Space Enable, Bus Master remaining disabled, DRIVER_OK remaining clear, and rejection of a non-quiesced device before further PCI writes.
