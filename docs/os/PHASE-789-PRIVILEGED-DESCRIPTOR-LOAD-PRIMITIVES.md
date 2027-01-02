# Phase 789 — Privileged x86-64 descriptor load primitives

## Implementation

Adds the CPL0 assembly primitives used by the Phase 788 activation coordinator:

- `nus_x86_64_arch_load_gdt`: executes LGDT, reloads CS through a far return,
  and reloads DS/ES/SS with the kernel data selector.
- `nus_x86_64_arch_load_task_register`: executes LTR for the supplied TSS
  selector.
- `nus_x86_64_arch_load_idt`: executes LIDT.

The C adapter exposes immutable `nus_x86_64_gdt_tss_ops` and
`nus_x86_64_idt_ops` callback tables. They can be passed to the Phase 699,
700 and 788 managers without embedding privileged instructions in those
portable state/configuration modules.

## Preconditions

These functions execute privileged instructions and must only be called at
CPL0. GDT/TSS/IDT storage and all stack/handler addresses must already be
mapped, writable/executable as appropriate, stable and pinned. The GDT must
preserve the established selectors (kernel code 0x08, kernel data 0x10, TSS
0x28). A failed or invalid descriptor load can fault immediately; this module
does not attempt recovery.

## Validation

The Phase 789 host regression checks callback table construction and non-null
entrypoints without executing privileged instructions. The native build links
the assembly and C adapter. Hardware execution remains a QEMU/boot integration
test, not a host unit test.
