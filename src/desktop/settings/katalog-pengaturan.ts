/**
 * Katalog resmi modul Pusat Pengaturan NUSANTARA OS.
 * Katalog ini mendefinisikan cakupan dan status implementasi, bukan mengklaim
 * semua layanan native sudah tersedia.
 */
export type StatusModulPengaturan = 'bertahap' | 'direncanakan';

export interface ModulPengaturan {
  id: string;
  nama: string;
  ringkasan: string;
  fitur: string[];
  statusAwal: StatusModulPengaturan;
}

export interface KategoriPengaturan {
  id: string;
  nama: string;
  ringkasan: string;
  ikon: string;
  modul: ModulPengaturan[];
}

const bertahap = (id: string, nama: string, ringkasan: string, ...fitur: string[]): ModulPengaturan => ({
  id, nama, ringkasan, fitur, statusAwal: 'bertahap',
});
const rencana = (id: string, nama: string, ringkasan: string, ...fitur: string[]): ModulPengaturan => ({
  id, nama, ringkasan, fitur, statusAwal: 'direncanakan',
});

/** Semua pengelolaan sistem ditempatkan di satu katalog Pengaturan. */
export const KATALOG_PENGATURAN: readonly KategoriPengaturan[] = [
  {
    id: 'sistem', nama: 'Sistem', ikon: 'monitor', ringkasan: 'Identitas, perilaku, dan komponen inti sistem.',
    modul: [
      bertahap('tentang-sistem', 'Tentang sistem', 'Versi, edisi, arsitektur, dan informasi NUSANTARA OS.', 'Informasi versi dan build', 'Lisensi dan komponen'),
      rencana('fitur-sistem', 'Fitur sistem', 'Kelola komponen dan fitur opsional sistem.', 'Aktifkan atau nonaktifkan fitur', 'Dependensi komponen'),
      rencana('lokalisasi', 'Bahasa dan wilayah', 'Bahasa antarmuka, format tanggal, waktu, dan wilayah.', 'Bahasa Indonesia', 'Tata letak papan ketik', 'Format regional'),
    ],
  },
  {
    id: 'tampilan', nama: 'Tampilan & Personalisasi', ikon: 'palette', ringkasan: 'Desktop, layar, tema, aksesibilitas, dan pengalaman pengguna.',
    modul: [
      bertahap('desktop', 'Desktop dan wallpaper', 'Wallpaper, tema, ikon, taskbar, dan menu utama.', 'Wallpaper', 'Tema terang/gelap', 'Ikon desktop', 'Taskbar dan menu utama'),
      bertahap('skala-layar', 'Layar', 'Resolusi, skala, orientasi, dan beberapa monitor.', 'Skala antarmuka'),
      bertahap('kecerahan-layar', 'Kecerahan layar', 'Atur kecerahan panel layar melalui kontrol perangkat Linux yang didukung.', 'Kecerahan 0–100%', 'Kontrol hanya aktif jika brightnessctl dan perangkat panel tersedia'),
      rencana('aksesibilitas', 'Aksesibilitas', 'Fitur bantu untuk semua pengguna.', 'Pembaca layar', 'Kontras tinggi', 'Pembesaran', 'Navigasi papan ketik'),
    ],
  },
  {
    id: 'aplikasi', nama: 'Aplikasi & Program', ikon: 'app-window', ringkasan: 'Pusat pengelolaan seluruh aplikasi yang terpasang.',
    modul: [
      bertahap('aplikasi-terpasang', 'Aplikasi terpasang', 'Daftar, pencarian, ukuran, sumber, dan versi aplikasi.', 'Daftar aplikasi', 'Penyimpanan aplikasi', 'Detail dan dependensi'),
      rencana('pasang-hapus-aplikasi', 'Pasang dan hapus aplikasi', 'Pemasangan, pembaruan, perbaikan, dan uninstall.', 'Pasang paket .NAS', 'Uninstall bersih dan konfirmasi', 'Perbaiki atau pulihkan aplikasi'),
      bertahap('izin-aplikasi', 'Izin aplikasi', 'Lihat dan kelola akses aplikasi ke data dan perangkat melalui host native.', 'Kamera dan mikrofon', 'Berkas dan lokasi', 'Jaringan dan notifikasi', 'Riwayat perubahan izin'),
      bertahap('aplikasi-bawaan', 'Aplikasi bawaan', 'Pilih aplikasi bawaan untuk jenis berkas dan protokol melalui host native.', 'Browser dan tautan web', 'Dokumen, gambar, audio, dan video', 'Asosiasi ekstensi dan format NUSANTARA'),
    ],
  },
  {
    id: 'toolbox', nama: 'Toolbox & Perangkat Lunak', ikon: 'tool', ringkasan: 'Kumpulan alat administrasi, diagnostik, dan pengembangan.',
    modul: [
      rencana('toolbox-sistem', 'Toolbox sistem', 'Alat pemeliharaan dan administrasi terpadu.', 'Pemeriksa sistem', 'Pembersih penyimpanan', 'Diagnostik'),
      bertahap('manajemen-perangkat-lunak', 'Manajemen perangkat lunak', 'Inventaris komponen, runtime, dan layanan perangkat lunak sistem.', 'Komponen sistem', 'Runtime dan pustaka', 'Layanan latar belakang'),
      rencana('alat-pengembang', 'Alat pengembang', 'SDK, runtime, compiler, dan alat pengembangan.', 'SDK dan toolchain', 'Runtime bahasa', 'Pengelola paket pengembang'),
      rencana('sumber-perangkat-lunak', 'Sumber perangkat lunak', 'Repositori, kanal rilis, dan verifikasi paket.', 'Repositori tepercaya', 'Tanda tangan paket', 'Kebijakan pembaruan'),
    ],
  },
  {
    id: 'perangkat', nama: 'Perangkat Keras & Driver', ikon: 'cpu', ringkasan: 'Inventaris perangkat, driver, firmware, dan diagnostik.',
    modul: [
      bertahap('inventaris-perangkat', 'Perangkat terhubung', 'Daftar perangkat dan status deteksinya.', 'Perangkat internal dan eksternal', 'ID perangkat', 'Status perangkat'),
      rencana('driver', 'Manajemen driver', 'Pasang, perbarui, pulihkan, dan hapus driver.', 'Driver jaringan', 'Driver grafis dan audio', 'Driver chipset dan periferal'),
      rencana('firmware', 'Firmware', 'Informasi firmware dan pembaruan yang tervalidasi.', 'Versi firmware', 'Verifikasi sumber', 'Pemulihan aman'),
    ],
  },
  {
    id: 'jaringan', nama: 'Jaringan & Internet', ikon: 'wifi', ringkasan: 'Koneksi, konfigurasi IP, DNS, VPN, dan diagnostik jaringan.',
    modul: [
      bertahap('koneksi', 'Koneksi', 'Preferensi dan status konektivitas.', 'Wi-Fi', 'Bluetooth', 'Ethernet'),
      rencana('ip-dns', 'IP dan DNS', 'Konfigurasi jaringan tingkat lanjut.', 'Alamat IP dan gateway', 'DNS manual/otomatis', 'IPv4 dan IPv6'),
      rencana('vpn-proxy', 'VPN dan proxy', 'Kelola profil VPN dan proxy.', 'Profil VPN', 'Proxy sistem', 'Kebijakan koneksi'),
      rencana('diagnostik-jaringan', 'Diagnostik jaringan', 'Pemeriksaan koneksi dan pemecahan masalah.', 'Uji koneksi', 'Rute jaringan', 'Log jaringan'),
    ],
  },
  {
    id: 'keamanan', nama: 'Keamanan & Privasi', ikon: 'shield-check', ringkasan: 'Perlindungan host, aplikasi, data, dan sesi pengguna.',
    modul: [
      bertahap('sesi-keamanan', 'Keamanan sesi', 'Preferensi dasar sesi dan notifikasi.', 'Kunci layar', 'Notifikasi'),
      bertahap('pusat-keamanan', 'Pusat keamanan', 'Status perlindungan dan rekomendasi keamanan.', 'Status keamanan perangkat Android', 'Inventaris StrongBox dan counter generasi', 'Riwayat aktivitas paket NAS'),
      rencana('antivirus', 'Antivirus dan perlindungan ancaman', 'Mesin pemindaian, karantina, dan pembaruan definisi.', 'Pemindaian berkas', 'Karantina', 'Perlindungan waktu nyata', 'Pembaruan definisi'),
      rencana('firewall', 'Firewall', 'Aturan lalu lintas masuk dan keluar.', 'Profil jaringan', 'Aturan aplikasi', 'Log firewall'),
      rencana('host-security', 'Keamanan host', 'Penguatan sistem, izin istimewa, dan isolasi.', 'Hak administrator', 'Sandbox aplikasi', 'Audit host'),
      rencana('enkripsi', 'Enkripsi dan privasi', 'Perlindungan data dan kontrol privasi.', 'Enkripsi penyimpanan', 'Pengelolaan kunci', 'Kontrol telemetri'),
    ],
  },
  {
    id: 'akun', nama: 'Akun & Hak Akses', ikon: 'users', ringkasan: 'Identitas pengguna, administrator, autentikasi, dan sesi.',
    modul: [
      bertahap('profil', 'Profil pengguna', 'Nama dan identitas yang tampil di desktop.', 'Nama pengguna'),
      rencana('akun-lokal', 'Pengguna dan grup', 'Kelola akun lokal, grup, dan peran.', 'Tambah/hapus pengguna', 'Grup pengguna', 'Hak administrator'),
      rencana('autentikasi', 'Masuk dan autentikasi', 'Metode masuk dan kebijakan sandi.', 'Kata sandi', 'PIN atau biometrik jika didukung', 'Kebijakan sesi'),
    ],
  },
  {
    id: 'penyimpanan', nama: 'Penyimpanan & Berkas', ikon: 'hard-drive', ringkasan: 'Disk, volume, ruang, pencadangan, dan pemulihan data.',
    modul: [
      rencana('disk-partisi', 'Disk dan partisi', 'Inventaris media penyimpanan dan volume.', 'Disk dan partisi', 'Format volume', 'Pemeriksaan kesehatan'),
      rencana('ruang-penyimpanan', 'Ruang penyimpanan', 'Analisis ruang dan pengelolaan berkas sementara.', 'Analisis penggunaan', 'Berkas sementara', 'Pembersihan aman'),
      rencana('cadangan', 'Pencadangan', 'Jadwal dan pemulihan data pengguna.', 'Cadangan lokal', 'Cadangan eksternal', 'Pemulihan berkas'),
    ],
  },
  {
    id: 'daya', nama: 'Daya, Baterai & Termal', ikon: 'battery-charging', ringkasan: 'Konsumsi energi, baterai, suhu, dan kebijakan daya.',
    modul: [
      rencana('profil-daya', 'Profil daya', 'Mode hemat, seimbang, dan performa.', 'Profil daya', 'Waktu tidur', 'Perilaku saat daya rendah'),
      rencana('kesehatan-baterai', 'Baterai dan termal', 'Kesehatan baterai dan pemantauan suhu.', 'Kesehatan baterai', 'Sensor suhu', 'Riwayat konsumsi'),
    ],
  },
  {
    id: 'kinerja', nama: 'Kinerja & Layanan Sistem', ikon: 'activity', ringkasan: 'Proses, layanan latar belakang, log, dan pemantauan sistem.',
    modul: [
      rencana('proses', 'Proses dan sumber daya', 'Pemantauan proses, CPU, memori, dan GPU.', 'Daftar proses', 'Pemakaian sumber daya', 'Penghentian proses dengan izin'),
      bertahap('layanan', 'Layanan sistem', 'Kelola layanan dan dependensinya.', 'Status layanan', 'Mulai/hentikan layanan', 'Kebijakan mulai otomatis'),
      rencana('log-sistem', 'Log dan diagnostik', 'Log sistem, laporan, dan ekspor diagnostik.', 'Log sistem', 'Laporan kerusakan', 'Ekspor diagnostik'),
    ],
  },
  {
    id: 'pembaruan', nama: 'Pembaruan & Pemulihan', ikon: 'refresh-cw', ringkasan: 'Pembaruan OS, aplikasi, driver, dan pemulihan sistem.',
    modul: [
      rencana('pembaruan-os', 'Pembaruan sistem', 'Pembaruan OS dan komponen inti.', 'Pemeriksaan pembaruan', 'Kanal stabil', 'Riwayat pembaruan'),
      rencana('pembaruan-driver-aplikasi', 'Pembaruan aplikasi dan driver', 'Pembaruan dari sumber tepercaya.', 'Pembaruan aplikasi', 'Pembaruan driver', 'Verifikasi tanda tangan'),
      rencana('pemulihan-sistem', 'Pemulihan sistem', 'Titik pemulihan, rollback, dan reset.', 'Titik pemulihan', 'Rollback pembaruan', 'Reset sistem'),
    ],
  },
  {
    id: 'waktu-bahasa', nama: 'Waktu, Bahasa & Wilayah', ikon: 'globe', ringkasan: 'Jam, kalender, bahasa, papan ketik, dan format wilayah.',
    modul: [
      rencana('tanggal-waktu', 'Tanggal dan waktu', 'Jam sistem dan zona waktu.', 'Zona waktu', 'Sinkronisasi waktu', 'Kalender'),
      rencana('bahasa-input', 'Bahasa dan masukan', 'Bahasa antarmuka dan metode masukan.', 'Bahasa Indonesia', 'Papan ketik', 'Metode masukan'),
    ],
  },
  {
    id: 'suara', nama: 'Suara, Kamera & Multimedia', ikon: 'volume-2', ringkasan: 'Perangkat audio, kamera, notifikasi, dan media.',
    modul: [
      bertahap('volume-ui', 'Preferensi suara', 'Kontrol volume, mute speaker, dan mute mikrofon default melalui PipeWire/WirePlumber.', 'Penggeser volume keluaran', 'Bisukan speaker', 'Bisukan mikrofon');
      rencana('perangkat-audio', 'Perangkat audio', 'Perangkat masukan dan keluaran audio.', 'Speaker dan headphone', 'Mikrofon', 'Volume per aplikasi'),
      rencana('kamera-media', 'Kamera dan multimedia', 'Perangkat kamera dan izin multimedia.', 'Kamera', 'Akses multimedia', 'Uji perangkat'),
    ],
  },
  {
    id: 'bantuan', nama: 'Bantuan & Administrasi', ikon: 'book-open', ringkasan: 'Dokumentasi, dukungan, status lisensi, dan administrasi lanjutan.',
    modul: [
      rencana('bantuan-sistem', 'Bantuan sistem', 'Panduan penggunaan dan pemecahan masalah.', 'Panduan NUSANTARA', 'Pusat bantuan'),
      rencana('administrasi-lanjutan', 'Administrasi lanjutan', 'Pengaturan administrator dan kebijakan organisasi.', 'Kebijakan sistem', 'Audit administrasi'),
    ],
  },
] as const;

export function cariModulPengaturan(id: string): ModulPengaturan | undefined {
  for (const kategori of KATALOG_PENGATURAN) {
    const modul = kategori.modul.find(item => item.id === id);
    if (modul) return modul;
  }
  return undefined;
}

export function hitungCakupanPengaturan() {
  const modul = KATALOG_PENGATURAN.flatMap(kategori => kategori.modul);
  return {
    kategori: KATALOG_PENGATURAN.length,
    modul: modul.length,
    bertahap: modul.filter(item => item.statusAwal === 'bertahap').length,
    direncanakan: modul.filter(item => item.statusAwal === 'direncanakan').length,
  };
}


/** Hasil pencarian global mempertahankan kategori asal agar navigasi tidak kehilangan konteks. */
export interface HasilPencarianModulPengaturan {
  kategoriId: string;
  kategoriNama: string;
  modul: ModulPengaturan;
}

/** Mencari seluruh modul; semua kata kueri harus cocok pada teks modul atau kategorinya. */
export function cariModulPengaturanGlobal(kueri: string): HasilPencarianModulPengaturan[] {
  const kata = kueri.trim().toLocaleLowerCase('id-ID').split(/\s+/).filter(Boolean);
  if (kata.length === 0) return [];
  return KATALOG_PENGATURAN.flatMap(kategori => kategori.modul
    .filter(modul => {
      const teks = [kategori.nama, modul.nama, modul.ringkasan, ...modul.fitur].join(' ').toLocaleLowerCase('id-ID');
      return kata.every(token => teks.includes(token));
    })
    .map(modul => ({ kategoriId: kategori.id, kategoriNama: kategori.nama, modul })));
}
