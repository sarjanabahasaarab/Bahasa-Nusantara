# Phase 768 — Explicit header sysroot for freestanding compile

## CI finding

Phase 767 removed the explicit multiarch include directory, but Clang's resource `stdint.h` still used `include_next` and resolved `/usr/include/stdint.h`; that host header then failed to find `bits/libc-header-start.h` under the cross target's include search.

## Change

Use an explicit host sysroot `/` with `/usr/include` and `/usr/include/x86_64-linux-gnu` for compile-time standard headers. Keep the compilation target `x86_64-unknown-none-elf`, `-ffreestanding`, `-fno-builtin`, and warnings-as-errors. These flags only make declarations available during compilation; the objects remain freestanding and are not linked against host libc.

## Validation

CI must confirm that both native source compilation and all hosted tests run. If the explicit sysroot still fails, replace the host-header dependency with a dedicated freestanding header shim rather than weakening compiler diagnostics.
