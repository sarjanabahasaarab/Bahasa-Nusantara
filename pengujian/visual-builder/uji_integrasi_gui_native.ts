/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Pengujian integrasi model Perancang Visual dengan GUI Framework.
 */
import { GambarWidget, InputTeksWidget, LabelWidget, TombolWidget, WadahWidget } from '../../src/gui';
import { buatAplikasiDariProyekVisual } from '../../src/visual-builder/native-gui';
import { buatHostPratinjauVisual } from '../../src/visual-builder/webview-host';
import type { ProyekVisual } from '../../src/visual-builder/model';

function pastikan(kondisi: boolean, pesan: string): void {
  if (!kondisi) throw new Error(`[GAGAL] ${pesan}`);
  console.log(`[LULUS] ${pesan}`);
}

async function utama(): Promise<void> {
  const proyek: ProyekVisual = {
    versi: 1,
    nama: 'Aplikasi Uji',
    komponen: [
      { id: 'judul', jenis: 'teks', judul: 'Judul', isi: 'Halo NUSANTARA', lebar: 'penuh' },
      { id: 'aksi', jenis: 'tombol', judul: 'Tombol simpan', isi: 'Simpan', lebar: 'otomatis' },
      { id: 'nama', jenis: 'masukan', judul: 'Nama', isi: 'Masukkan nama', lebar: 'penuh' },
      { id: 'logo', jenis: 'gambar', judul: 'Logo', isi: 'aset/logo.png', lebar: 'penuh' },
      { id: 'info', jenis: 'kartu', judul: 'Informasi', isi: 'Keterangan aplikasi', lebar: 'penuh' },
    ],
  };
  let idAksi = '';
  let jumlahAksi = 0;
  const hasil = buatAplikasiDariProyekVisual(proyek, async (id) => {
    idAksi = id;
    jumlahAksi++;
  });

  pastikan(hasil.akar instanceof WadahWidget, 'Akar aplikasi adalah wadah GUI native');
  pastikan(hasil.akar.anak.length === 5, 'Semua lima komponen masuk ke pohon widget');
  pastikan(hasil.widgetPerKomponen.get('judul') instanceof LabelWidget, 'Komponen teks menjadi LabelWidget');
  pastikan(hasil.widgetPerKomponen.get('aksi') instanceof TombolWidget, 'Komponen tombol menjadi TombolWidget');
  pastikan(hasil.widgetPerKomponen.get('nama') instanceof InputTeksWidget, 'Komponen masukan menjadi InputTeksWidget');
  pastikan(hasil.widgetPerKomponen.get('logo') instanceof GambarWidget, 'Komponen gambar menjadi GambarWidget');
  pastikan(hasil.widgetPerKomponen.get('info') instanceof WadahWidget, 'Komponen kartu menjadi wadah dengan label anak');
  pastikan(hasil.jendela.kontenUtama === hasil.akar, 'Pohon widget terpasang ke jendela aplikasi');
  pastikan(hasil.akar.serialisasi().anak.length === 5, 'Pohon widget dapat diserialisasi untuk backend GUI');

  const tombol = hasil.widgetPerKomponen.get('aksi');
  if (!(tombol instanceof TombolWidget)) throw new Error('Widget tombol tidak ditemukan');
  await tombol.klik();
  pastikan(jumlahAksi === 1 && idAksi === 'aksi', 'Klik tombol meneruskan aksi dengan ID komponen yang benar');

  const masukan = hasil.widgetPerKomponen.get('nama');
  if (!(masukan instanceof InputTeksWidget)) throw new Error('Widget masukan tidak ditemukan');
  masukan.setNilai('Sibro');
  pastikan(masukan.getNilai() === 'Sibro', 'Widget masukan menyimpan nilai yang diubah');

  hasil.aplikasi.hancurkan();

  const tanpaAksi = buatAplikasiDariProyekVisual({
    versi: 1,
    nama: 'Tombol Tanpa Aksi',
    komponen: [{ id: 'mandiri', jenis: 'tombol', judul: 'Mandiri', isi: 'Tekan', lebar: 'penuh' }],
  });
  const tombolMandiri = tanpaAksi.widgetPerKomponen.get('mandiri');
  if (!(tombolMandiri instanceof TombolWidget)) throw new Error('Tombol tanpa callback tidak dibuat');
  pastikan(tombolMandiri.id === 'visual_0_mandiri', 'ID tombol tetap stabil tanpa callback');
  pastikan(tombolMandiri.gaya.lebar === '100%', 'Gaya tombol tetap diterapkan tanpa callback');
  tanpaAksi.aplikasi.hancurkan();

  const host = buatHostPratinjauVisual({
    versi: 1,
    nama: 'Pratinjau Native',
    komponen: [
      { id: 'host-judul', jenis: 'teks', judul: 'Judul', isi: 'Tampilan dari pohon GUI', lebar: 'penuh' },
      { id: 'host-tombol', jenis: 'tombol', judul: 'Aksi', isi: 'Jalankan aksi', lebar: 'otomatis' },
    ],
  }, 0);
  try {
    const urlHost = await host.mulai();
    const responsHost = await fetch(urlHost);
    const htmlHost = await responsHost.text();
    pastikan(responsHost.ok, 'Host WebView membuka halaman jendela melalui loopback HTTP');
    pastikan(htmlHost.includes('Tampilan dari pohon GUI'), 'Host WebView merender teks dari pohon widget native');
    pastikan(htmlHost.includes('Jalankan aksi'), 'Host WebView merender tombol dari pohon widget native');
    await host.perbarui();
    pastikan(host.adaptor.getPortAktif() > 0, 'Host WebView memilih port loopback yang tersedia');
  } finally {
    await host.hentikan();
  }

  console.log('\nTotal pengujian integrasi GUI visual: 17 — seluruhnya lulus.');
}

utama().catch((galat) => {
  console.error(galat);
  throw galat;
});
