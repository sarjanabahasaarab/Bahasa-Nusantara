# Phase 221 — ARM64 framebuffer boot activation contract

## Delivered
- Adds a native activation coordinator that consumes the validated framebuffer
  boot plan, maps its reserved virtual window, and invokes animation frame 0
  only after a complete mapping is reported.
- Adds `nusantara_arm64_framebuffer_boot_splash_render_frame()` so a boot-progress
  loop can draw later frames through the retained mapping; it validates the
  boot plan before delegating to the guarded renderer.
- Retains the window lease and mapping in caller-owned state for the display
  lifetime.
- Preserves partial page-table installation as a recovery-required state;
  it never draws on a partial mapping or releases its lease.
- Adds strict C11 tests for successful map-and-draw, partial mapping, clean
  mapping failure, and invalid boot plans. It also verifies that frames differ, the animation
wraps deterministically, and invalid plan arguments are rejected.

## Required call order
1. Decode and publish the FDT framebuffer handoff.
2. Initialize PMM, page-table allocator, and the kernel VA window.
3. Build the framebuffer boot plan and bind the window.
4. Establish EL1 page tables and enable EL1 translation.
5. Call `nusantara_arm64_framebuffer_boot_splash_activate()`.
6. Keep the returned mapping and lease alive while the framebuffer is used.

## Integration boundary
The coordinator is deliberately not called from `boot-main.c` yet. The
current boot entry does not construct a complete kernel VA layout, page-table
allocator, or EL1 identity-map manifest, and enabling translation without
those guarantees risks losing the executing image, stack, DTB, or UART.
The caller must invoke this function only after EL1 translation and the
allocator/window are live. CI validates the coordinator contract, not a
visible QEMU or physical-device splash.
