# Phase 771 — Apply freestanding header isolation to the native kernel build

## Finding

Phase 769 isolated the dedicated freestanding compile workflow, but the actual `scripts/build-kernel-native.ts` pipeline had a separate Clang invocation and did not inherit those include flags. Its native payload compilation could therefore still resolve host libc headers when compiling the newly linked process modules.

## Change

The native build's shared compile flags now use `-nostdinc`, the repository-owned `src/runtime/os/freestanding-include` standard type headers, and the x86_64 freestanding string declarations. This makes the real kernel payload build use the same explicit freestanding header policy as the CI compile contract.

## Validation

The PR must pass the native kernel build, static analysis, and QEMU/ISO workflows. No successful build or boot is claimed until those jobs complete.
