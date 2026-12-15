import assert from 'node:assert/strict';
import { verifikasiBuktiIntegritasNative } from '../../src/desktop/settings/verifikasi-integritas-paket-native';
import type { ManifestPaketTerpadu } from '../../src/desktop/settings/mesin-pemasangan-terpadu';

const hash = 'a'.repeat(64);
const manifest: ManifestPaketTerpadu = {
  id: 'contoh.app', nama: 'Contoh', platformAsal: 'linux', format: 'deb',
  platformTarget: 'linux', ukuranByte: 1024, sha256: hash, sumber: 'repo-tepercaya',
};
const bukti = { sumber: 'host-native' as const, berkasDipilihNative: true as const, ukuranByte: 1024, sha256: hash };

assert.equal(verifikasiBuktiIntegritasNative(manifest, bukti).valid, true);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, sha256: 'b'.repeat(64) }).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, ukuranByte: 2048 }).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, sumber: 'renderer' as unknown as 'host-native' }).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, berkasDipilihNative: false as unknown as true }).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, sha256: 'xyz' }).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, ukuranByte: 0 }).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, ukuranByte: 4 * 1024 * 1024 * 1024 + 1 }).valid, false);
assert.equal(verifikasiBuktiIntegritasNative({ ...manifest, sha256: 'invalid' }, bukti).valid, false);
assert.equal(verifikasiBuktiIntegritasNative({ ...manifest, ukuranByte: -1 }, bukti).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(manifest, undefined).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(null as unknown as ManifestPaketTerpadu, bukti).valid, false);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, sha256: hash.toUpperCase() }).valid, true);
assert.equal(verifikasiBuktiIntegritasNative(manifest, { ...bukti, sumber: 'renderer' as 'host-native' }).alasan.length > 0, true);
console.log('Fase 407: 14 pemeriksaan integritas paket native lulus.');
