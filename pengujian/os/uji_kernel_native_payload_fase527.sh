#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
cd "$ROOT"
bash scripts/build-kernel "$TMP/nusantara-phase527.elf"
test -s "$TMP/nusantara-phase527.elf"
test -s "$TMP/nusantara-phase527.elf.native.json"
grub-file --is-x86-multiboot2 "$TMP/nusantara-phase527.elf"
llvm-readelf -l "$TMP/nusantara-phase527.elf" | grep -q 'LOAD'
node - "$TMP/nusantara-phase527.elf.native.json" <<'NODE'
const fs = require('node:fs');
const m = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
if (m.phase !== 527 || m.architecture !== 'x86_64' || m.format !== 'ELF64') throw new Error('Manifest Phase527 tidak valid');
if (m.nativePayloadIncludedInExecutableLoadSegment !== true) throw new Error('Payload native tidak tercatat masuk PT_LOAD');
if (m.nativePayloadExecutedByBootstrap !== false) throw new Error('Status eksekusi bootstrap harus jujur');
if (!Number.isInteger(m.nativePayloadBytes) || m.nativePayloadBytes <= 0) throw new Error('Payload native kosong');
if (!/^[a-f0-9]{64}$/.test(m.nativePayloadSha256)) throw new Error('SHA-256 payload native tidak valid');
console.log('[LULUS] Phase 527 native payload ELF integration');
NODE
