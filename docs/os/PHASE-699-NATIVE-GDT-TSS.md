# Phase 699 — Native x86-64 GDT and TSS

Adds a C representation of the seven-entry GDT and 104-byte 64-bit TSS,
including the 16-byte available-TSS descriptor at selector 0x28. Kernel/user
code and data descriptors preserve the selectors used by the existing ABI.

The manager validates higher-half, 16-byte-aligned kernel addresses; exposes
RSP0 and IST1–IST7 setters; and installs the GDT and task register through
platform callbacks. The callback boundary keeps privileged LGDT/LTR instructions
out of hosted tests. A real platform callback must execute LGDT, reload segment
registers as required by its entry path, then execute LTR with selector 0x28
at CPL0.

The supplied GDT and TSS addresses must identify the actual stable mapped
objects. The caller must provide a valid mapped kernel RSP0 and IST stacks
before enabling user-mode transitions or assigning IST vectors.

Validation: sh pengujian/os/uji_x86_64_native_gdt_tss_fase699.sh.

This phase does not claim interrupt gates, syscall MSRs, CR3 switching, or a
complete Ring 3 transition.
