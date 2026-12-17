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
node - "$TMP/nusantara-phase527.elf.native.json" "$TMP/nusantara-phase527.elf" <<'NODE'
const fs = require('node:fs');
const m = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
if (m.phase !== 527 || m.architecture !== 'x86_64' || m.format !== 'ELF64') throw new Error('Manifest Phase527 tidak valid');
if (m.nativePayloadIncludedInExecutableLoadSegment !== true) throw new Error('Payload native tidak tercatat masuk PT_LOAD');
if (m.nativePayloadExecutedByBootstrap !== false) throw new Error('Status eksekusi bootstrap harus jujur');
if (!Number.isInteger(m.nativePayloadBytes) || m.nativePayloadBytes <= 0) throw new Error('Payload native kosong');
if (!/^[a-f0-9]{64}$/.test(m.nativePayloadSha256)) throw new Error('SHA-256 payload native tidak valid');
const image = fs.readFileSync(process.argv[3]);
const payload = image.subarray(m.nativePayloadFileOffset, m.nativePayloadFileOffset + m.nativePayloadBytes);
if (payload.length !== m.nativePayloadBytes) throw new Error('Payload native terpotong dari ELF');
const digest = require('node:crypto').createHash('sha256').update(payload).digest('hex');
if (digest !== m.nativePayloadSha256) throw new Error('Payload native dalam ELF tidak cocok dengan SHA-256 manifest');
const phoff = Number(image.readBigUInt64LE(32));
const phentsize = image.readUInt16LE(54);
const phnum = image.readUInt16LE(56);
let executableLoad = false;
for (let i = 0; i < phnum; i++) {
  const p = phoff + i * phentsize;
  if (image.readUInt32LE(p) === 1 && (image.readUInt32LE(p + 4) & 1) !== 0) {
    const offset = Number(image.readBigUInt64LE(p + 8));
    const size = Number(image.readBigUInt64LE(p + 32));
    if (m.nativePayloadFileOffset >= offset && m.nativePayloadFileOffset + m.nativePayloadBytes <= offset + size) executableLoad = true;
  }
}
if (!executableLoad) throw new Error('Payload native tidak tercakup dalam segmen PT_LOAD executable');
console.log('[LULUS] Phase 527 native payload benar-benar tertanam di PT_LOAD ELF64');
NODE
