# Phase 655 — x86_64 Higher-Half Virtual Address Layout

## Findings

The linker generator defaults to `0xFFFFFFFF80000000`, while the bootstrap direct map starts at `0xFFFF800000000000`. A previous kernel-stack base constant reused the direct-map base, which could collide with already mapped physical aliases. The layout is now centralized and the stack arena moved to its own PML4 slot.

## Canonical region ownership

| PML4 slot | Base | Owner | Bounded initial arena |
|---:|---|---|---:|
| 256 | `0xFFFF800000000000` | Direct map | 64 MiB physical bootstrap map |
| 288 | `0xFFFF900000000000` | Kernel heap | 16 MiB initial target |
| 320 | `0xFFFFA00000000000` | PCI MMIO | 256 MiB |
| 352 | `0xFFFFB00000000000` | Kernel stacks | 256 MiB |
| 511 | `0xFFFFFFFF80000000` | Kernel image | Linker-controlled |

Each PML4 slot spans 512 GiB. The table defines address ownership; it does not claim all pages are mapped. Page-table managers install only the pages they own.

## Changes

- Add `x86-64-virtual-layout.h` as the shared native layout contract.
- Make the bootstrap direct-map constants refer to the shared layout.
- Move the PMM-backed kernel stack arena away from the direct-map alias.
- Correct linker and boot architecture documentation.
- Update the CLI memory map output to distinguish direct map, heap, PCI MMIO, stacks and kernel image.

## Safety boundary

The PCI MMIO arena is now explicitly reserved by address-space policy, but it is not yet activated in the boot path. Before runtime mapping, the MMIO manager must be initialized with this base/size and the page-table backend must enforce device cache attributes and synchronous TLB invalidation. No device DMA or disk I/O is enabled by this phase.
