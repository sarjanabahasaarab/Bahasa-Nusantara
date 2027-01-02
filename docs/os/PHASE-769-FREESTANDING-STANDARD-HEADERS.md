# Phase 769 — Isolated freestanding standard headers

## Root cause

The explicit host sysroot still allowed Clang's resource `stdint.h` to chain into the host `/usr/include/stdint.h`. The workflow then failed when the target include search did not resolve the glibc multiarch `bits/libc-header-start.h` header.

## Change

The kernel compile workflow now uses `-nostdinc` and a repository-owned, minimal freestanding `stdint.h` / `stddef.h` shim built solely from compiler predefined integer and size types. It does not include host libc headers. Hosted unit-test scripts remain unchanged and compile against the host C library as test executables.

## Validation

The Phase 729 workflow compiles the selected kernel C sources with `--target=x86_64-unknown-none-elf`, `-ffreestanding`, `-nostdinc`, `-fno-builtin`, and warnings-as-errors, then executes the native regression scripts. Merge only after the freestanding compile and regression steps pass.
