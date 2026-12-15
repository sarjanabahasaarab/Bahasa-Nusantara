import assert from 'node:assert/strict';
import { normalisasiInformasiSistem } from '../../src/desktop/settings/inventaris-sistem';

const valid = normalisasiInformasiSistem({
  identitas: { namaOs: 'NUSANTARA OS', versi: '0.1', arsitektur: 'x86_64', build: 12 },
  perangkat: { prosesor: 'CPU Contoh', intiLogis: 8, ramTotalMb: 16384, penyimpananTotalBytes: 512 * 1024 ** 3 },
  perangkatLunak: { runtime: ['NUSANTARA Runtime'], driverTerpasang: 4 },
});
assert.equal(valid?.identitas.namaOs, 'NUSANTARA OS');
assert.equal(valid?.perangkat.intiLogis, 8);
assert.equal(valid?.perangkat.ramTotalMb, 16384);
assert.equal(valid?.perangkatLunak.runtime?.[0], 'NUSANTARA Runtime');

const terbatas = normalisasiInformasiSistem({
  identitas: { namaOs: 'x'.repeat(181), versi: 12 },
  perangkat: { intiLogis: -1, ramTotalMb: 1.5, penyimpananTotalBytes: Number.MAX_SAFE_INTEGER + 1 },
  perangkatLunak: { runtime: ['A', 3, 'B'.repeat(101)] },
});
assert.equal(terbatas?.identitas.namaOs, undefined);
assert.equal(terbatas?.identitas.versi, undefined);
assert.equal(terbatas?.perangkat.intiLogis, undefined);
assert.equal(terbatas?.perangkat.ramTotalMb, undefined);
assert.equal(terbatas?.perangkat.penyimpananTotalBytes, undefined);
assert.deepEqual(terbatas?.perangkatLunak.runtime, ['A']);

assert.equal(normalisasiInformasiSistem(null), undefined);
assert.equal(normalisasiInformasiSistem([]), undefined);
assert.equal(normalisasiInformasiSistem('bukan objek'), undefined);
console.log('LULUS: normalisasi inventaris sistem Fase 505');
