/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji Fase 450 — endpoint API pusat keamanan perangkat.
 */
import assert from 'node:assert/strict';
import { AplikasiWeb } from '../../src/web/aplikasi';
import { daftarkanRuteKeamananPerangkat } from '../../src/web/ruteKeamananPerangkat';
import { PengelolaPerangkatSesiWebSocket, PenyimpanPerangkatSesiMemori } from '../../src/realtime/websocket/websocketDeviceSessionManager';

const waktu = 1_800_000_000_000;
const store = new PenyimpanPerangkatSesiMemori();
const revoked: string[] = [];
await store.simpan({ idPengguna: 'user-a', idSesi: 'session-current', idPerangkat: 'phone-a', namaPerangkat: 'Ponsel utama', platform: 'android', dibuatPada: waktu - 1000, terakhirAktifPada: waktu, kedaluwarsaPada: waktu + 60000 });
await store.simpan({ idPengguna: 'user-a', idSesi: 'session-old', idPerangkat: 'laptop-a', namaPerangkat: 'Laptop', platform: 'windows', dibuatPada: waktu - 2000, terakhirAktifPada: waktu - 1000, kedaluwarsaPada: waktu + 60000 });
await store.simpan({ idPengguna: 'user-b', idSesi: 'session-foreign', idPerangkat: 'phone-b', namaPerangkat: 'Perangkat asing', platform: 'android', dibuatPada: waktu - 2000, terakhirAktifPada: waktu - 1000, kedaluwarsaPada: waktu + 60000 });
const manager = new PengelolaPerangkatSesiWebSocket({ penyimpan: store, cabutSesi: async id => { revoked.push(id); }, sekarang: () => waktu });
const app = new AplikasiWeb();
daftarkanRuteKeamananPerangkat(app.router, {
  pengelola: manager,
  identifikasiSesi: async req => {
    if (req.ambilTajuk('x-csrf-token') !== 'csrf-valid' && req.metode !== 'GET') return null;
    const user = req.ambilTajuk('x-test-user');
    if (user === 'user-a') return { idPengguna: 'user-a', idSesi: 'session-current' };
    if (user === 'user-b') return { idPengguna: 'user-b', idSesi: 'session-foreign' };
    return null;
  },
});
async function request(metode: string, jalur: string, user?: string, csrf = true) {
  return app.uji({ metode, jalur, tajuk: { ...(user ? { 'x-test-user': user } : {}), ...(csrf ? { 'x-csrf-token': 'csrf-valid' } : {}) } });
}
let jumlah = 0;
async function uji(nama: string, fn: () => Promise<void>) { await fn(); jumlah++; console.log('[LULUS] ' + nama); }

await uji('permintaan tanpa sesi ditolak', async () => {
  const r = await request('GET', '/api/akun/keamanan/perangkat');
  assert.equal(r.status, 401);
});
await uji('daftar hanya berisi perangkat pengguna dan tidak membocorkan ID sesi', async () => {
  const r = await request('GET', '/api/akun/keamanan/perangkat', 'user-a');
  assert.equal(r.status, 200);
  const body = JSON.parse(r.body);
  assert.deepEqual(body.perangkat.map((x: any) => x.idPerangkat), ['phone-a', 'laptop-a']);
  assert.equal(JSON.stringify(body).includes('session-current'), false);
  assert.equal(body.perangkat[0].perangkatSaatIni, true);
});
await uji('identitas dari badan permintaan tidak dapat mengganti pemilik sesi', async () => {
  const r = await app.uji({ metode: 'DELETE', jalur: '/api/akun/keamanan/perangkat/phone-b', tajuk: { 'x-test-user': 'user-a', 'x-csrf-token': 'csrf-valid' }, badan: { idPengguna: 'user-b' } });
  assert.equal(r.status, 200);
  assert.deepEqual(revoked, []);
});
await uji('mutasi tanpa perlindungan CSRF ditolak', async () => {
  const r = await request('POST', '/api/akun/keamanan/perangkat/cabut-lainnya', 'user-a', false);
  assert.equal(r.status, 401);
});
await uji('cabut perangkat lain mempertahankan sesi aktif', async () => {
  const r = await request('POST', '/api/akun/keamanan/perangkat/cabut-lainnya', 'user-a');
  assert.equal(r.status, 200);
  assert.deepEqual(revoked, ['session-old']);
  assert.equal(JSON.parse(r.body).sesiSaatIniDipertahankan, true);
});
await uji('endpoint perangkat tidak membocorkan kepemilikan silang', async () => {
  const r = await request('DELETE', '/api/akun/keamanan/perangkat/phone-b', 'user-a');
  assert.equal(r.status, 200);
  assert.deepEqual(revoked, ['session-old']);
});
console.log(`Fase 450: ${jumlah}/6 pengujian lulus.`);
