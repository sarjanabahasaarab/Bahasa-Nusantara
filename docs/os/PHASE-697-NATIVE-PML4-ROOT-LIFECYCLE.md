# Phase 697 — Native PML4 root lifecycle

Implements the concrete create_root/destroy_root callbacks required by Phase 696.

Creation allocates a fresh PML4 via the platform page-table allocator, copies only entries 256–511 from a persistent kernel template, and leaves entries 0–255 empty for user mappings. It rejects any higher-half PML4 entry carrying the USER bit. Kernel page-table subtrees are shared and must outlive all derived address spaces.

Destruction requires a matching address-space ID and physical root, verifies that every lower-half PML4 entry is absent, and releases only the private root page. Shared kernel subtrees are never freed here. Failed release leaves ownership state intact so destruction can be retried.

The manager does not switch CR3. The caller must ensure the root is inactive on every CPU before destruction and serialize lifecycle operations. Page-table callbacks must be SMP-safe; synchronous invalidation is required at initialization as a platform contract.

Validation: run sh pengujian/os/uji_x86_64_native_address_space_root_fase697.sh.

This phase does not claim Ring 3 execution, user stack setup, syscall entry, or bootable desktop readiness.
