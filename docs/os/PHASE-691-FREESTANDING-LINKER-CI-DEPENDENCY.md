# Phase 691 — Freestanding linker dependency in CI

The Phase 688 regression workflow successfully ran the VirtIO-to-GPT-to-NUSFS root mount integration test, but its subsequent freestanding kernel build failed before compilation/linking because the runner did not have `ld.lld` installed (`spawnSync ld.lld ENOENT`).

The workflow now installs the native toolchain packages `clang`, `lld`, and `llvm` explicitly before invoking the kernel build script. This aligns the workflow with the toolchain prerequisites already used by the project's QEMU and ARM64 build workflows.

This is a CI environment repair, not a change to kernel code. The native link and downstream QEMU/ISO validations must still pass before the build is considered validated.
