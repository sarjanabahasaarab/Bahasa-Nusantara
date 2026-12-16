import { strict as assert } from 'node:assert';
import { bacaRingkasanKeamananNAS, validasiRingkasanKeamananNAS } from '../../src/desktop/settings/layanan-pusat-keamanan-terpadu';

const valid = {
  sukses: true, mode: 'READ_ONLY_INVENTORY', pesan: 'OK',
  jumlahPaket: 2, ditandatanganiTepercaya: 1, ditandatanganiBelumTepercaya: 1,
  tanpaTandaTangan: 0, temuanKatalog: 0, jumlahPenerbit: 1, jumlahTerpasang: 1,
  instalasiSehat: 1, instalasiBermasalah: 0, instalasiDitandatanganiTepercaya: 1,
  instalasiDitandatanganiBelumTepercaya: 0, instalasiTanpaTandaTangan: 0,
  instalasiTandaTanganTidakValid: 0, instalasiTrustStoreTidakTersedia: 0,
  perangkat: { strongBoxFeatureAdvertised: true, counterReadSuccessful: false,
    counterStatus: 'UNAVAILABLE', observedGeneration: null, antiRollbackReady: false },
};
assert.equal(validasiRingkasanKeamananNAS(valid), true);
assert.equal(bacaRingkasanKeamananNAS(null).sukses, false);
assert.equal(bacaRingkasanKeamananNAS({ bacaRingkasanPusatKeamanan: () => 'rusak' }).sukses, false);
assert.equal(bacaRingkasanKeamananNAS({ bacaRingkasanPusatKeamanan: () => JSON.stringify(valid) }).sukses, true);
assert.equal(bacaRingkasanKeamananNAS({ bacaRingkasanPusatKeamanan: () => { throw new Error('private'); } }).sukses, false);

for (const invalid of [
  {...valid, mode: 'AUTHORIZE_INSTALL'},
  {...valid, perangkat: {...valid.perangkat, antiRollbackReady: true}},
  {...valid, jumlahPaket: -1},
  {...valid, jumlahPenerbit: 1.5},
  {...valid, perangkat: {...valid.perangkat, observedGeneration: -2}},
  {...valid, perangkat: {...valid.perangkat, counterReadSuccessful: true, observedGeneration: null, counterStatus: 'OK'}},
  {...valid, perangkat: null},
  {...valid, sukses: false},
]) assert.equal(validasiRingkasanKeamananNAS(invalid), false);

const read = bacaRingkasanKeamananNAS({ bacaRingkasanPusatKeamanan: () => ({
  ...valid, perangkat: {...valid.perangkat, counterReadSuccessful: true, observedGeneration: 4, counterStatus: 'OK'},
}) });
assert.equal(read.sukses, true);
assert.equal(read.perangkat?.antiRollbackReady, false);
console.log('Fase 426 — kontrak Pusat Keamanan Terpadu: LULUS (14 skenario).');
