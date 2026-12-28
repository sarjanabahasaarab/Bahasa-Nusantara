# Phase 687 — Root-mount fixture include regression

## Root cause

The Phase 686 integration fixture included `uji_fs_mount_v3_partuuid.c`, which already renames the nested standalone test's `main` before including `uji_fs_mount_v3.c`. The new integration fixture added a second `main` macro around that include. The preprocessor reported a macro redefinition and then a duplicate `main` symbol under the strict `-Werror` build.

## Fix

Remove the redundant outer macro wrapper. Keep the existing helper fixture's own scoped rename, which already isolates its standalone entry point. Production code is unchanged.

## Validation

The Phase 687 workflow recompiles and runs the complete fake VirtIO -> block adapter -> GPT PARTUUID -> NUSFS v3 root mount integration test.
