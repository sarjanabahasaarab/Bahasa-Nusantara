# Phase 767 — Freestanding header isolation

## CI finding

After the Phase 766 enum correction, the Phase 729 job reached native C compilation but failed while resolving glibc's `bits/libc-header-start.h`. The compile command explicitly added `/usr/include/x86_64-linux-gnu` while targeting `x86_64-unknown-none-elf` with `-nostdinc`, allowing the compiler's freestanding standard integer header wrapper to chain into host glibc headers.

## Change

Remove the host multiarch libc include directory from freestanding compile commands. Keep Clang's resource include directory, `-ffreestanding`, `-nostdinc`, `-fno-builtin`, `-Wall`, `-Wextra`, and `-Werror` unchanged. Hosted test scripts continue using the host compiler and their normal headers.

## Validation

The Phase 729 workflow must rerun all freestanding objects and native integration tests. This change does not claim a successful compile until CI confirms it.
