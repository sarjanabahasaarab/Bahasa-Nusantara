# Phase 690 — PARTUUID fixture guards and root mount diagnostics

## Fixture contract

The PARTUUID fixture's disk callbacks are required by its standalone `main`, but unused when the file is included as a helper by the VirtIO integration test. Guard both the callback implementations and standalone `main` with `NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN`. This preserves standalone test behavior and avoids unused-function errors in the integration translation unit.

## Root mount failure diagnostics

The VirtIO root integration test now reports the bridge result, GPT status, filesystem status, I/O counters and adapter state before asserting success. This distinguishes device/partition discovery failures from filesystem mount failures without weakening assertions.

## Validation

Run both the standalone PARTUUID fixture and the VirtIO -> GPT -> NUSFS root integration fixture with strict compiler warnings.
