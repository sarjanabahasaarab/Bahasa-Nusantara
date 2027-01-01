# Phase 759 — Native initramfs boot diagnostic

## Change

The native boot callback previously printed only a generic
`NUSANTARA_INITRAMFS_NATIVE_VALIDATION_FAILED` marker. The initramfs probe
already returns distinct negative status codes for module lookup, invalid
module bounds, length overflow, direct-map initialization, PMM reservation,
direct-map resolution, ROFS mount, empty mount, and system-seed contract
failure.

The boot callback now prints the returned status as an eight-digit
hexadecimal value before returning the existing boot error code. No probe
semantics or failure handling are changed.

## Purpose

The next QEMU run can identify the failing validation stage from serial output
without weakening archive, PMM, or memory-map validation.

## Boundary

This is diagnostic instrumentation only. It does not resolve the underlying
initramfs failure and does not claim a successful boot.
