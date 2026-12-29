# Phase 696 — Native x86_64 ELF64 address-space backend

## Purpose

Phase 695 added a transactional ELF64 loader behind callbacks. Phase 696 supplies the native adapter that connects those callbacks to the existing physical-frame allocator, bootstrap direct map, and x86_64 page-table mapper.

## Implemented

- `elf64-space-backend.h/.c` defines a bounded, caller-owned backend and exposes the exact `nus_x86_64_elf64_load_ops` contract consumed by Phase 695.
- User data frames are allocated from the native PMM and resolved through the established bootstrap direct map. Frames outside the mapped direct-map range are rejected and returned to the PMM.
- User mappings use `nus_x86_64_pt_map_user_page` and are recorded only after a successful map. W^X is enforced by the existing page-table contract and checked again by the adapter.
- Teardown unmaps pages with their original permissions, then releases their frames. Metadata is retained when unmap or frame release fails so the caller can retry.
- A failed release of a frame that was never transferred to the address space is retained in `pending_release_frame` and retried before later allocation or teardown.
- Initialization requires a synchronous TLB invalidation callback and a valid physical-address width. The backend and metadata storage are caller-owned; no dynamic allocation is performed.
- The Phase 696 host fixture checks strict C11 compilation, callback wiring, metadata initialization, invalid physical-width rejection, zero-capacity rejection, and the synchronous invalidation requirement.

## Address-space lifecycle boundary

The platform supplies `create_root` and `destroy_root` hooks. `create_root` must create a fresh inactive PML4 and install the kernel's supervisor-only higher-half mappings before returning it. `destroy_root` is invoked only after every tracked user mapping is removed and its frame is released.

This adapter does not fabricate a PML4 root, copy kernel mappings, switch CR3, or claim that Ring 3 execution is active. Those operations belong to the platform address-space lifecycle implementation and must be connected through the supplied hooks. The adapter is therefore a native page-table/PMM bridge, not a complete process manager.

## Concurrency and safety

Calls on one backend must be externally serialized. Page-table mutations use the supplied page-table operations; an SMP-capable configuration must provide `invalidate_page_sync`. PMM concurrency must be configured by the platform before use. The root lifecycle callbacks must obey the same address-space serialization contract.

## Validation

Run:

```sh
bash pengujian/os/uji_x86_64_elf64_space_backend_fase696.sh
```

The fixture is also wired into `.github/workflows/phase696-x86-elf64-address-space-backend.yml`.

## Not yet implemented

- A production `create_root`/`destroy_root` implementation wired to the boot-time kernel root and its kernel mapping policy.
- User stack and guard-page creation on the native root.
- TSS/RSP0 setup and privilege transition.
- Ring 3 execution, syscall ABI integration, scheduler activation, and `/init` startup.