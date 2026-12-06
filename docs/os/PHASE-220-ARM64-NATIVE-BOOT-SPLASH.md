# Phase 220 — Native ARM64 framebuffer boot splash

## Delivered
- Adds a freestanding C renderer for the NUSANTARA identity.
- Adds `nusantara_arm64_framebuffer_boot_splash_draw_frame()` for deterministic
  loading frames: the red and white indicator dashes move in opposite
  directions beneath the emblem, with a repeatable wraparound period.
- The renderer does not own a timer; the boot coordinator must supply a frame
  counter at its chosen cadence.
- Requires a live framebuffer-window mapping, a nonzero mapped page count,
  a matching physical descriptor, and a complete pixel span before writing.
- Refuses to draw while the mapping is inactive or marked for page-table recovery.
- Handles the four validated 32-bit simple-framebuffer channel layouts.
- Keeps all pixel writes within the descriptor's stride/height bounds.

## Validation
The dedicated GitHub Actions job compiles with strict C11 warnings-as-errors
and exercises the mapped/unmapped/recovery gates, minimum dimensions, and
physical descriptor mismatch.

## Explicit integration boundary
This phase adds the native renderer and its safe mapping contract. It does not
wire framebuffer mapping into `boot-main.c`: that entry currently publishes
the FDT handoff and initializes PMM, but does not activate the kernel MMU or
call the framebuffer boot-plan/map path. A later phase must establish the
architecture's real MMU activation order and call the renderer only after
successful `framebuffer_window_map`. No QEMU or physical-device splash is
claimed by this contract test.
