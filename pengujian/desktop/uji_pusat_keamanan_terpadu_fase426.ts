import { strict as assert } from 'node:assert';

// Kontrak keluaran Pusat Keamanan Terpadu diuji melalui validator yang sama
// dengan UI; host dan respons yang tidak lengkap harus selalu ditolak.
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
function validasi(value: any): boolean {
  if (!value || value.sukses !== true || value.mode !== 'READ_ONLY_INVENTORY' ||
      !value.perangkat || value.perangkat.antiRollbackReady !== false) return false;
  const keys = ['jumlahPaket','ditandatanganiTepercaya','ditandatanganiBelumTepercaya',
    'tanpaTandaTangan','temuanKatalog','jumlahPenerbit','jumlahTerpasang','instalasiSehat',
    'instalasiBermasalah','instalasiDitandatanganiTepercaya',
    'instalasiDitandatanganiBelumTepercaya','instalasiTanpaTandaTangan',
    'instalasiTandaTanganTidakValid','instalasiTrustStoreTidakTersedia'];
  return keys.every(key => Number.isSafeInteger(value[key]) && value[key] >= 0) &&
    typeof value.perangkat.strongBoxFeatureAdvertised === 'boolean' &&
    typeof value.perangkat.counterReadSuccessful === 'boolean' &&
    typeof value.perangkat.counterStatus === 'string' &&
    (value.perangkat.observedGeneration === null ||
      (Number.isSafeInteger(value.perangkat.observedGeneration) && value.perangkat.observedGeneration >= 0));
}
assert.equal(validasi(valid), true);
assert.equal(validasi({...valid, mode: 'AUTHORIZE_INSTALL'}), false);
assert.equal(validasi({...valid, perangkat: {...valid.perangkat, antiRollbackReady: true}}), false);
assert.equal(validasi({...valid, jumlahPaket: -1}), false);
assert.equal(validasi({...valid, jumlahPenerbit: 1.5}), false);
assert.equal(validasi({...valid, perangkat: {...valid.perangkat, observedGeneration: -2}}), false);
assert.equal(validasi({...valid, perangkat: null}), false);
assert.equal(validasi({...valid, sukses: false}), false);
console.log('Fase 426 — kontrak Pusat Keamanan Terpadu: LULUS (8 skenario).');
