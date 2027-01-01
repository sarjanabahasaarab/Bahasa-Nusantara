# Phase 758 — Native IDT regression and Phase 528 manifest fixes

## CI findings

The post-Phase-757 workflow exposed three independent regression-test/build
contract problems:

1. The Phase 700 test expected the wrong middle 16 bits for handler address
   `0xffff800000200123`. The correct offset_middle is `0x0020`.
2. The Phase 704 atomic-preflight test expected vector 17 to be zero after a
   failed reconfiguration, although the vector had already been configured by
   the successful initial batch. The test now snapshots and compares the
   original descriptor to verify no partial mutation.
3. The native build manifest emitted `phase: 728` while Phase 528 workflow
   validation requires `phase: 528`. The manifest now reports the correct
   pipeline phase.

## Scope

These changes correct the test oracle and metadata contract. They do not
change interrupt runtime behavior or claim successful IRQ0 delivery.
