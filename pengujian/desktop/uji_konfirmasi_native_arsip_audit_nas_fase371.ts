import assert from 'node:assert/strict';
import {
  buatKonfirmasiPemulihanArsipAuditNative,
  validasiDetailKonfirmasiPemulihanArsipNAS,
} from '../../src/host/paket/audit-paket-nas-native-confirmation';

const detail = {
  nama: 'audit-0123456789abcdef01234567.nas-archive.json',
  sha256: 'a'.repeat(64),
  ukuranByte: 4096,
  terenkripsi: true,
};
assert.equal(validasiDetailKonfirmasiPemulihanArsipNAS(detail), true);
assert.equal(validasiDetailKonfirmasiPemulihanArsipNAS({ ...detail, nama: '../arsip' }), false);
assert.equal(validasiDetailKonfirmasiPemulihanArsipNAS({ ...detail, sha256: 'xyz' }), false);
assert.equal(validasiDetailKonfirmasiPemulihanArsipNAS({ ...detail, ukuranByte: 0 }), false);
assert.equal(validasiDetailKonfirmasiPemulihanArsipNAS({ ...detail, terenkripsi: 'ya' as unknown as boolean }), false);

let permintaan: any;
const setujui = buatKonfirmasiPemulihanArsipAuditNative(async p => { permintaan = p; return true; });
assert.equal(await setujui(detail), true);
assert.equal(permintaan.judul, 'Konfirmasi pemulihan arsip audit');
assert.equal(permintaan.rincian.find((r: any) => r.label === 'SHA-256').nilai, detail.sha256);
assert.equal(permintaan.rincian.find((r: any) => r.label === 'Enkripsi').nilai, 'Ya');
assert.equal(permintaan.tindakanBerisiko, true);

const batal = buatKonfirmasiPemulihanArsipAuditNative(async () => false);
assert.equal(await batal(detail), false, 'Pembatalan wajib menolak pemulihan.');
assert.equal(await setujui({ ...detail, ukuranByte: Number.MAX_SAFE_INTEGER + 1 }), false);
const gagal = buatKonfirmasiPemulihanArsipAuditNative(async () => { throw new Error('dialog gagal'); });
assert.equal(await gagal(detail), false, 'Kegagalan dialog harus fail-closed.');
console.log('Fase 371: 10 pemeriksaan kontrak konfirmasi native lulus.');
