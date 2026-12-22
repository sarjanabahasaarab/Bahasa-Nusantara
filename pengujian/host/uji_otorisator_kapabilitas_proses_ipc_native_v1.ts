import assert from 'node:assert/strict';
import { buatOtorisatorKapabilitasProsesIPCNativeV1, type KonteksProsesTerpercayaIPCNativeV1 } from '../../src/host/otorisator-kapabilitas-proses-ipc-native-v1';

const sesi = { idSesi: 'session-0001', subjek: 'akun-uji' };
let konteks: KonteksProsesTerpercayaIPCNativeV1 = {
  idSesi: sesi.idSesi, subjek: sesi.subjek, idProses: 42, generasiProses: 'generation-0001',
  kapabilitas: ['jaringan.baca'], administratorDisahkan: false,
};
const otorisator = buatOtorisatorKapabilitasProsesIPCNativeV1({
  bacaKonteksProsesTerpercaya: async () => konteks,
});

assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'bacaKonfigurasi'), true);
assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'aturRadio'), false,
  'pengguna biasa tidak boleh mengubah radio tanpa kapabilitas khusus dan admin');
assert.equal(await otorisator.izinkan(sesi, 'paket', 'daftar'), false,
  'kapabilitas jaringan tidak boleh memberi akses paket');
assert.equal(await otorisator.izinkan(sesi, 'keamanan', 'metode-tidak-dikenal'), false);

konteks = { ...konteks, kapabilitas: ['jaringan.ubah'] };
assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'aturRadio'), false,
  'kapabilitas mutasi saja tidak dapat mengangkat hak administrator');
konteks = { ...konteks, administratorDisahkan: true };
assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'aturRadio'), true);
assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'aturKonfigurasi'), true);

konteks = { ...konteks, idProses: 43 };
assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'aturRadio'), false,
  'satu sesi tidak boleh berpindah ke PID lain walau token generasinya sama');
konteks = { ...konteks, idProses: 42 };

konteks = { ...konteks, generasiProses: 'generation-0002' };
assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'aturRadio'), false,
  'perubahan generasi proses dalam sesi yang sama harus ditolak');

otorisator.cabutSesi(sesi.idSesi);
konteks = { ...konteks, generasiProses: 'generation-0001', dicabut: true };
assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'aturRadio'), false);
konteks = { ...konteks, dicabut: false, idSesi: 'session-other', subjek: 'akun-lain' };
assert.equal(await otorisator.izinkan(sesi, 'jaringan', 'aturRadio'), false,
  'konteks proses tidak boleh dipakai lintas sesi/subjek');

console.log('Fase 519: default-deny, kapabilitas layanan, hak administrator, generasi PID, pencabutan lulus.');
