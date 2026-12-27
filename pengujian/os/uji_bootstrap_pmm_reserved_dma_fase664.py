#!/usr/bin/env python3
"""Phase 664: keep native batch-release exclusions aligned with the boot reservation catalog."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[2]
encoder = (root / "src/compiler/targets/kernel/x86-bootstrap-encoder.ts").read_text()
probe = (root / "src/runtime/os/arch/x86_64/bootstrap-dma-runtime-probe.c").read_text()

catalog = encoder.split("export const X86_BOOTSTRAP_FIXED_RESERVATIONS", 1)[1].split("] as const", 1)[0]
native = probe.split("static const bootstrap_reserved_range bootstrap_fixed_reservations[]", 1)[1].split("};", 1)[0]
ts_ranges = [(int(a, 16), int(b, 16)) for a, b in re.findall(r"start:\s*0x([0-9a-fA-F]+),\s*end:\s*0x([0-9a-fA-F]+)", catalog)]
c_ranges = [(int(a, 16), int(b, 16)) for a, b in re.findall(r"\{0x([0-9a-fA-F]+)u,\s*0x([0-9a-fA-F]+)u\}", native)]
assert ts_ranges, "boot reservation catalog was not parsed"
assert ts_ranges == c_ranges, f"native DMA exclusions differ from boot catalog: {ts_ranges!r} != {c_ranges!r}"
assert "bootstrap_frame_is_reserved(base + i * UINT64_C(4096))" in probe
assert probe.index("bootstrap_frame_is_reserved(base + i * UINT64_C(4096))") < probe.index("owned_map[word] &= ~mask")
assert "bootstrap_reserved_release_guard_probe()" in probe
assert "bootstrap_frame_intersects_catalog(base + i * UINT64_C(4096)) != 0" in probe
assert "bootstrap_dynamic_reserved_release_guard_probe()" in probe
assert "catalog_count > 160u" in probe
assert "*free_count > *managed_count - count" in probe
# Phase 677: free bitmap polarity matches native PMM (set=unavailable,
# clear=free); batch release validates set bits then clears them atomically.
assert "if ((owned_map[word] & mask) == 0u || (free_map[word] & mask) == 0u)" in probe
assert "owned_map[word] &= ~mask;" in probe
assert "free_map[word] &= ~mask;" in probe
assert "free_map[word] |= mask;" not in probe.split("static uint64_t bootstrap_release_run", 1)[1].split("/* Phase 664", 1)[0]
print("[LULUS] Phase 664: batch DMA release preserves fixed and dynamic boot reservations.")
