#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Phase 668 boot-order regression for the production ARM64 PMM adapter."""
from pathlib import Path

boot = Path("src/runtime/os/arch/arm64/boot-main.c").read_text()
build = Path("scripts/build-arm64-image.mjs").read_text()

bootstrap = boot.index('NUSANTARA_ARM64_PMM_BOOTSTRAP_OK')
install = boot.index('nusantara_arm64_pmm_guard_init(&pmm_guard,&allocator)')
installed = boot.index('NUSANTARA_ARM64_PMM_GUARD_INSTALLED')
counts = boot.index('nusantara_os_pmm_total_frames(&allocator)')
allocate = boot.index('nusantara_os_pmm_allocate(&allocator')
assert bootstrap < install < installed < counts < allocate, (
    "PMM guard must be installed after PMM init and before all allocator use"
)
assert 'static nusantara_arm64_pmm_guard_t pmm_guard;' in boot
assert "'src/runtime/os/arch/arm64/arm64-pmm-guard.c'" in build
assert "'nusantara_arm64_pmm_guard_init'" in build
assert 'NUSANTARA_ARM64_PMM_GUARD_INSTALL_FAILED' in boot
print("[LULUS] Phase 668 ARM64 PMM guard is linked and installed before PMM access.")
