import {
  BATAS_IPC_SISTEM_V1,
  validasiPermintaanIPCNativeV1,
} from '../../src/host/kontrak-ipc-layanan-sistem-native-v1';

function pastikan(kondisi: boolean, pesan: string): void {
  if (!kondisi) throw new Error(pesan);
}
const dasar = {
  tipe: 'sistem:permintaan',
  versiProtokol: 1,
  id: 'uji_514',
  layanan: 'jaringan',
  metode: 'daftarPerangkat',
  argumen: [],
};

function main(): void {
  let jumlah = 0;
  const cek = (kondisi: boolean, pesan: string) => { pastikan(kondisi, pesan); jumlah++; };
  const valid = validasiPermintaanIPCNativeV1(dasar);
  cek(valid.valid, 'Permintaan jaringan yang sah diterima');
  if (valid.valid) cek(valid.permintaan.id === 'uji_514', 'ID korelasi dipertahankan');

  cek(!validasiPermintaanIPCNativeV1({ ...dasar, versiProtokol: 2 }).valid, 'Versi protokol berbeda ditolak');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, tipe: 'host:permintaan' }).valid, 'Tipe pesan lain ditolak');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, id: 'id tidak sah' }).valid, 'ID tidak aman ditolak');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, layanan: 'shell', metode: 'jalankan' }).valid, 'Layanan arbitrer ditolak');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, metode: 'constructor' }).valid, 'Metode arbitrer ditolak');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, tambahan: true }).valid, 'Properti tambahan ditolak');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, argumen: Array(5).fill('x') }).valid, 'Argumen berlebih ditolak');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, argumen: [Number.NaN] }).valid, 'Angka non-finite ditolak');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, argumen: ['x'.repeat(5000)] }).valid, 'Teks terlalu panjang ditolak');
  let nested: Record<string, unknown> = { nilai: 1 };
  for (let i = 0; i < 10; i++) nested = { berikut: nested };
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, argumen: [nested] }).valid, 'Kedalaman payload berlebih ditolak');
  const kunciBerbahaya = JSON.parse('{"nested":{"__proto__":{"tercemar":true}}}');
  cek(!validasiPermintaanIPCNativeV1({ ...dasar, argumen: [kunciBerbahaya] }).valid, 'Kunci prototype berbahaya ditolak');

  const mutasiTanpaAlasan = validasiPermintaanIPCNativeV1({
    ...dasar, metode: 'aturRadio', argumen: ['wifi0', true],
  });
  cek(!mutasiTanpaAlasan.valid, 'Mutasi tanpa alasan ditolak');
  const mutasi = validasiPermintaanIPCNativeV1({
    ...dasar, metode: 'aturRadio', argumen: ['wifi0', true], alasan: 'Aktifkan jaringan kantor',
  });
  cek(mutasi.valid, 'Mutasi dengan alasan diterima');
  cek(!validasiPermintaanIPCNativeV1({
    ...dasar, metode: 'aturRadio', argumen: ['wifi0', true], alasan: 'ubah',
  }).valid, 'Alasan terlalu pendek ditolak');
  cek(!validasiPermintaanIPCNativeV1({
    ...dasar, metode: 'daftarPerangkat', alasan: 'tidak diperlukan',
  }).valid, 'Alasan pada operasi baca ditolak');
  cek(!validasiPermintaanIPCNativeV1(null).valid, 'Null ditolak');
  cek(!validasiPermintaanIPCNativeV1([]).valid, 'Array sebagai pesan ditolak');
  cek(BATAS_IPC_SISTEM_V1.ukuranMaksimumByte === 65536, 'Batas pesan 64 KiB ditetapkan');
  cek(!validasiPermintaanIPCNativeV1({
    ...dasar, argumen: ['x'.repeat(65000), 'y'.repeat(2000)],
  }).valid, 'Pesan lebih besar dari 64 KiB ditolak');

  console.log(`Fase 514: ${jumlah} pemeriksaan protokol IPC native v1 selesai.`);
}
main();
