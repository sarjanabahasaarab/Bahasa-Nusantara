# Phase 658 — disable PCI I/O decoding during BAR sizing

## Finding

The BAR sizing routine disabled PCI Memory Space Enable and Bus Master before writing all-ones sizing masks, but it left PCI I/O Space Enable unchanged. An I/O BAR can be probed while I/O decoding remains active, which violates the required isolation for the configuration transaction.

## Change

- Define the PCI Command I/O Space Enable bit in the shared x86_64 PCI configuration contract.
- Clear I/O Space Enable, Memory Space Enable, and Bus Master before any BAR sizing write.
- Read back and verify that all three command bits are clear before probing.
- Restore I/O and Memory Space Enable to their exact original states.
- Continue to leave Bus Master disabled after probing, even if it was enabled before the operation.
- Verify the restored I/O and Memory Space bits and fail closed on mismatch.

## Regression coverage

The Phase 656/657 host contract test now starts with I/O decoding, memory decoding, and Bus Master enabled. The fake PCI transport asserts that all three are disabled at the instant every BAR sizing mask is written. It also checks that I/O and Memory Space Enable are restored on both successful and rejected probes, while Bus Master remains disabled and the config lock is released.

## Safety boundary

This remains a sizing-only operation. It does not assign BAR addresses, map MMIO, activate a device, authorize DMA, or prove that outstanding device transactions have drained. The caller must still ensure the function is unclaimed and quiesced before probing.
