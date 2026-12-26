# Phase 652 — MMIO Virtual Address Reservation

## Scope

This phase adds a kernel-owned, bounded reservation manager for the x86-64
canonical virtual address arena used by MMIO mappings. It is an allocator
for virtual ranges only; it does not create page-table entries and does not
touch PCI configuration space or hardware.

## Contract

- The platform supplies the arena base and size. No kernel virtual-address
  base is guessed or hard-coded by this module.
- The arena must be page aligned, entirely within one 48-bit canonical half (low or high),
  and selected to exclude the kernel image, stacks, direct map, firmware/runtime
  mappings, and all other virtual address owners.
- Reservations are page-sized, first-fit, and aligned to a power of two of at
  least 4 KiB.
- A fixed caller-owned table bounds the number of live reservations to 128.
- A lock/unlock callback pair is mandatory. The manager serializes reservation
  and release metadata updates while holding that lock.
- Release requires an exact handle match (slot, generation, base, and size).
  Reused slots receive a new generation, preventing stale handles from freeing
  a later owner's range.
- Failure to acquire the lock leaves manager state unchanged.

## Integration boundary

The existing PCI MMIO mapper already accepts reserve/release callbacks. The
next integration step will adapt these functions to that callback ABI and
supply a platform-selected arena after the kernel's actual virtual memory map
has been inspected. The page-table mapper remains responsible for mapping
physical BAR pages with device cache policy and synchronous TLB invalidation.

## Not included

- No invented virtual address layout or reserved range.
- No BAR sizing writes or BAR assignment.
- No PCI Memory Space or Bus Master enable.
- No DMA, VirtIO feature negotiation, queue activation, or disk I/O.
- No root filesystem mount or formatting.

## Validation

The dedicated workflow compiles with C11 strict warnings and tests first-fit
placement, alignment, collision avoidance, exact ownership, stale/forged
handle rejection, lock failure, arena exhaustion, and canonical boundary
validation.
