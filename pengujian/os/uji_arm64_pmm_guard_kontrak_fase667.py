#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Static contract regression for the AArch64 PMM IRQ guard.

The architecture instructions are additionally assembled by the Phase 667
freestanding cross-compile job; this test guards the intended save/mask/restore
sequence and acquire/release ordering against accidental source regressions.
"""
from pathlib import Path

source = Path("src/runtime/os/arch/arm64/arm64-pmm-guard.c").read_text()
header = Path("src/runtime/os/arch/arm64/arm64-pmm-guard.h").read_text()

required = (
    '"mrs %0, daif\\n\\t"',
    '"msr daifset, #2\\n\\t"',
    '"isb"',
    '__atomic_exchange_n(&guard->held, 1u, __ATOMIC_ACQUIRE)',
    '*token = (uintptr_t)daif;',
    '__atomic_store_n(&guard->held, 0u, __ATOMIC_RELEASE)',
    '"msr daif, %0\\n\\t"',
    'nusantara_os_pmm_set_guard(',
)
for fragment in required:
    assert fragment in source, f"missing AArch64 PMM guard contract: {fragment}"

assert "FIQ/SError handlers must not call into this PMM guard." in header
assert "daifset, #2" in source, "only IRQ mask bit I must be set"
assert "msr daif, %0" in source, "exact prior DAIF must be restored"
assert "sti" not in source.lower(), "x86 interrupt instructions must not leak into ARM64"
print("[LULUS] Phase 667 AArch64 PMM DAIF save/mask/restore contract.")
