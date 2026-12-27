# Phase 656 — Safe PCI BAR Resource Discovery

## Purpose

VirtIO PCI BAR mapping requires a trusted size for each assigned BAR. The existing read-only BAR decoder intentionally did not guess sizes. Phase 656 adds a separate, explicit resource-discovery operation for an unclaimed and quiesced PCI function.

## Probe sequence

1. The caller must ensure the function is unclaimed and quiesced.
2. The routine serializes the complete config-space transaction.
3. It clears PCI Memory Space Enable and Bus Master and verifies both are clear.
4. It saves each BAR, writes the sizing mask, reads the mask, and restores the exact original BAR value(s).
5. It computes the size for I/O, 32-bit memory, below-1-MiB memory, and 64-bit memory BARs; validates power-of-two size and base alignment.
6. It restores the original Memory Space Enable state, but deliberately leaves Bus Master disabled.

## Safety boundary

- This is not BAR assignment and does not choose new addresses.
- It does not map BARs or dereference device MMIO.
- It does not enable Bus Master or authorize DMA.
- It cannot prove that outstanding device transactions have drained; the caller must quiesce the device and ensure no active driver owns it.
- Every BAR is restored and read back before its size is accepted.
- A failed restore is reported as an error and must block subsequent device activation.

## Validation

The host regression models 32-bit memory, I/O, 64-bit memory, upper-dword, and unimplemented BARs. It verifies size calculations, exact BAR restoration, Memory Space Enable restoration, Bus Master disablement, and malformed-mask rejection.


## Phase 659 — I/O BAR reserved-bit validation

The I/O BAR sizing path now rejects bit 1 when set in either the programmed BAR or the returned sizing mask. Bit 1 is reserved and is no longer silently discarded by the address/size mask.

The regression test covers both malformed cases and verifies that the programmed BAR remains unchanged, I/O and Memory Space Enable are restored, Bus Master remains disabled, and the PCI configuration lock is released.


The same reserved-bit invariant is enforced by the read-only BAR decoder (Phase 542): it returns a distinct error for an I/O BAR with bit 1 set and clears the output structure. The Phase 542 host test covers both valid and malformed I/O BAR encodings.