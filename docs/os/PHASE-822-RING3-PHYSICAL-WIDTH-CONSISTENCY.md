# Phase 822 — Match physical-address width across Ring-3 allocators

## Temuan audit

Ring-3 launch preflight validated the PML4 root and kernel-stack frames against the physical-address width reported by the kernel-stack manager. However, the ELF image backend and user-stack manager retain their own `physical_address_bits` settings. The process-image initializer only requires those two user-side settings to agree with each other; preflight did not compare either setting with the kernel manager.

A configuration mismatch could therefore allow the user ELF or user-stack allocator to accept a physical frame address that the CPU/kernel configuration cannot address. Matching PML4 roots alone does not prove that all frames allocated for the address space obey the same physical limit.

## Perbaikan

- Require the ELF PMM backend, user-stack manager, and kernel-stack manager to advertise the same physical-address width before accepting the Ring-3 launch packet.
- Reject a mismatch as `NUS_X86_64_LAUNCH_IMAGE_MISMATCH` before publishing any packet fields.
- Extend the Phase 734 regression fixture to independently mismatch the ELF backend and user-stack physical widths, and verify the output packet remains cleared.

## Batas validasi

This closes a preflight configuration-consistency gap. It does not prove that every frame returned by an allocator is valid unless each allocator independently enforces its configured width. It does not switch CR3, activate GS_BASE, schedule the process, or execute IRETQ. Local execution and CI status must be checked separately; no ISO or hardware-readiness claim is made.
