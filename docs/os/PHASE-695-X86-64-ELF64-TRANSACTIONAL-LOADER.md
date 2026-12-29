# Phase 695 — x86_64 transactional ELF64 loader

## Implemented

Adds a native x86_64 loader for the static ELF64 executable format accepted by Phase 693. It validates the image before creating an address space, requires page-aligned segment virtual addresses, and rejects page-rounded segment overlaps so each user page has one unambiguous owner and permission policy.

For each segment page, the loader requests an aligned physical frame and writable kernel alias, clears the entire frame, copies the file-backed bytes, then maps it with USER permissions and the segment's read/write/execute policy. The zero-filled tail supplies BSS semantics. The ELF validator already rejects writable+executable segments.

## Transaction and ownership contract

The caller supplies callbacks for fresh inactive address-space creation/destruction, page allocation/release, and user-page mapping. A frame is transferred to the address space only when map succeeds. If mapping fails, the current untransferred frame is released and destruction rolls back all previously mapped frames. If rollback itself fails, the loader returns `ROLLBACK_FAILURE` rather than masking the cleanup failure.

The address-space destroy callback must unmap and release every frame successfully transferred to that space. It must never destroy an active address space. This callback contract keeps architecture-specific page-table and PMM ownership in the existing backend rather than duplicating them in the ELF loader.

## Validation

The strict C11 fixture checks successful executable/data segment loading, page permissions, full-page zeroing and BSS, allocation failure, map failure, address-space creation failure, rollback failure, and unsupported unaligned segment layout, and preflight rejection of images exceeding the 16 MiB page quota before address-space creation. The workflow also reruns the Phase 595 bootstrap page-table fixture.

## Not implemented

This does not switch CR3, configure TSS/IST, create a user stack, enter ring 3, define syscall ABI, create a process scheduler, or start `/init`. The callback backend still needs to be wired to a real inactive x86_64 address-space manager before native userspace execution.
