# Phase 688 — Root fixture and freestanding PCI build regression

## Root mount test fixture

The PARTUUID fixture provides useful static helpers but also defines a standalone test entry point. The VirtIO root integration test includes the fixture in its own translation unit, so it now defines `NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN` around the include. The fixture guards only its standalone main with that macro; its format, GPT, and mount helpers remain available to integration tests.

## Native freestanding build

The PCI resource probe uses `memset` to clear an invalid BAR result. The kernel already links a freestanding `memset` implementation, but the module was compiled without its declaration. The freestanding string header now declares it, and the native build command includes that header directory for the PCI resource module.

## Validation

The dedicated workflow compiles/runs the VirtIO -> GPT PARTUUID -> NUSFS v3 root mount integration and builds the freestanding native kernel with strict warnings. The complete QEMU and ISO workflows remain additional release gates.
