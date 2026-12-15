import { HostManajemenPerangkat } from '../../src/host/keamanan/host-manajemen-perangkat';
import { jalankanPermintaanHostAPIV1, statusHostAPIV1 } from '../../src/host/router-host-api-v1';
import {
  PengelolaPerangkatSesiWebSocket,
  PenyimpanPerangkatSesiMemori,
} from '../../src/realtime/websocket/websocketDeviceSessionManager';

function pastikan(kondisi: boolean, pesan: string): void {
  if (!kondisi) throw new Error(pesan);
}

async function main(): Promise<void> {
  const penyimpan = new PenyimpanPerangkatSesiMemori();
  const sekarang = 1_800_000_000_000;
  const dicabut: string[] = [];
  const pengelola = new PengelolaPerangkatSesiWebSocket({
    penyimpan, sekarang: () => sekarang,
    cabutSesi: async id => { dicabut.push(id); },
  });
  await pengelola.daftarkan({ idPengguna: 'akun-a', idSesi: 'sesi-kini' }, {
    idPerangkat: 'perangkat-1', namaPerangkat: 'Ponsel NUSANTARA', platform: 'android',
  });
  await pengelola.daftarkan({ idPengguna: 'akun-a', idSesi: 'sesi-lama' }, {
    idPerangkat: 'perangkat-2', namaPerangkat: 'Laptop', platform: 'linux',
  });
  await pengelola.daftarkan({ idPengguna: 'akun-b', idSesi: 'sesi-orang' }, {
    idPerangkat: 'perangkat-3', namaPerangkat: 'Perangkat lain', platform: 'web',
  });

  let identitas = { idPengguna: 'akun-a', idSesi: 'sesi-kini' };
  const host = new HostManajemenPerangkat({
    pengelola, identitasTerverifikasi: () => identitas,
  });
  const statusApi = statusHostAPIV1({ versiApi: 1, aplikasi: { async listar() { return { berhasil: true, aplikasi: [] }; } }, keamanan: host });
  pastikan(statusApi.keamanan.daftarPerangkat && statusApi.keamanan.cabutPerangkat && statusApi.keamanan.cabutPerangkatLain, 'Kapabilitas keamanan muncul pada Host API');
  const responsApi = await jalankanPermintaanHostAPIV1({ versiApi: 1, aplikasi: { async listar() { return { berhasil: true, aplikasi: [] }; } }, keamanan: host }, {
    tipe: 'host:permintaan', id: 'uji_keamanan', layanan: 'keamanan', metode: 'daftarPerangkat', argumen: [],
  });
  pastikan(responsApi.berhasil, 'Router Host API meneruskan daftar perangkat');
  const metodeTidakDiizinkan = await jalankanPermintaanHostAPIV1({ versiApi: 1, aplikasi: { async listar() { return { berhasil: true, aplikasi: [] }; } }, keamanan: host }, {
    tipe: 'host:permintaan', id: 'uji_keamanan_bebas', layanan: 'keamanan', metode: 'hapusSemua', argumen: [],
  });
  pastikan(!metodeTidakDiizinkan.berhasil, 'Metode keamanan bebas tidak boleh dieksekusi');

  const daftar = await host.daftar();
  pastikan(daftar.berhasil && daftar.perangkat.length === 2, 'Daftar hanya memuat perangkat milik akun terautentikasi');
  pastikan(daftar.perangkat.some(p => p.perangkatSaatIni), 'Sesi saat ini ditandai');
  pastikan(!('idSesi' in daftar.perangkat[0]) && !('idPengguna' in daftar.perangkat[0]), 'ID sesi dan pengguna tidak diekspos ke UI');

  const tolak = await host.cabutPerangkat('../akun-b');
  pastikan(!tolak.berhasil && dicabut.length === 0, 'ID perangkat traversal ditolak tanpa pencabutan');
  const cabut = await host.cabutPerangkatLain();
  pastikan(cabut.berhasil && cabut.dicabut === 1 && dicabut[0] === 'sesi-lama', 'Pencabutan perangkat lain mempertahankan sesi saat ini');

  identitas = { idPengguna: 'akun-b', idSesi: 'sesi-orang' };
  const isolasi = await host.daftar();
  pastikan(isolasi.berhasil && isolasi.perangkat.length === 1 && isolasi.perangkat[0].idPerangkat === 'perangkat-3', 'Identitas diambil dari resolver tepercaya, bukan argumen renderer');

  const tanpaSesi = new HostManajemenPerangkat({
    pengelola, identitasTerverifikasi: () => ({ idPengguna: '', idSesi: '' }),
  });
  const gagal = await tanpaSesi.daftar();
  pastikan(!gagal.berhasil && gagal.perangkat.length === 0, 'Tanpa identitas terverifikasi harus gagal tertutup');

  console.log('Fase 450: 10 pemeriksaan manajemen perangkat Host API lulus.');
}

main().catch(error => { console.error(error); process.exitCode = 1; });
