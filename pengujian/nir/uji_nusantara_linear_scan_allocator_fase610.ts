/** Phase 610 — uji allocator linear scan. */
import assert from 'node:assert/strict';
import { alokasikanRegisterLinearScan } from '../../src/compiler/targets/kernel/nusantara-linear-scan-allocator.js';

const hasil = alokasikanRegisterLinearScan([
  { nilai: 'a', mulai: 0, akhir: 4 },
  { nilai: 'b', mulai: 1, akhir: 3 },
  { nilai: 'c', mulai: 3, akhir: 6 },
], 2);
assert.equal(hasil.register.get('a'), 0);
assert.equal(hasil.register.get('b'), 1);
assert.equal(hasil.register.get('c'), 1);
assert.equal(hasil.spill.length, 0);

const tekanan = alokasikanRegisterLinearScan([
  { nilai: 'panjang', mulai: 0, akhir: 10 },
  { nilai: 'pendek1', mulai: 1, akhir: 2 },
  { nilai: 'pendek2', mulai: 2, akhir: 3 },
], 1);
assert.equal(tekanan.register.get('panjang'), undefined);
assert.equal(tekanan.register.get('pendek1'), 0);
assert.equal(tekanan.register.get('pendek2'), 0);
assert.deepEqual(tekanan.spill.map(x => x.nilai), ['panjang']);

const semuaSpill = alokasikanRegisterLinearScan([
  { nilai: 'x', mulai: 0, akhir: 5 },
  { nilai: 'y', mulai: 1, akhir: 4 },
], 1);
assert.equal(semuaSpill.register.has('x'), false);
assert.equal(semuaSpill.register.get('y'), 0);
assert.deepEqual(semuaSpill.spill.map(x => x.nilai), ['x']);

assert.throws(() => alokasikanRegisterLinearScan([{ nilai: 'a', mulai: -1, akhir: 2 }], 1), /tidak valid/u);
assert.throws(() => alokasikanRegisterLinearScan([{ nilai: 'a', mulai: 0, akhir: 1 }, { nilai: 'a', mulai: 2, akhir: 3 }], 1), /duplikat/u);
assert.throws(() => alokasikanRegisterLinearScan([], 0), /Jumlah register/u);
assert.throws(() => alokasikanRegisterLinearScan([{ nilai: 'a', mulai: 0, akhir: 1 }], 1.5), /Jumlah register/u);
console.log('[LULUS] Phase 610: alokasi deterministik, reuse, spill, interval invalid, duplikasi.');
