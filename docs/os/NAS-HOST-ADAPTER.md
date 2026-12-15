# Kontrak adapter host Pusat Aplikasi NAS

Versi kontrak: **1**.

Pusat Aplikasi di aplikasi web membaca adapter pada `window.nusantaraOS.nas`. Host native/desktop/mobile harus memasang objek ini sebelum React merender halaman. Browser biasa tidak mempunyai akses filesystem OS dan akan tetap menampilkan status belum tersambung.

## Operasi read-only

Adapter versi 1 menyediakan empat fungsi:

- `bacaKatalog()`: memanggil `daftarKatalogNAS` pada direktori katalog yang dipilih host.
- `bacaAplikasiTerpasang()`: memanggil `daftarAplikasiNAS` pada direktori aplikasi yang dipilih host.
- `periksaKesehatan()`: memanggil `periksaKesehatanAplikasiNAS` pada direktori aplikasi yang dipilih host.
- `bacaRiwayatVersi(idAplikasi)`: memetakan ID aplikasi ke direktori instalasi yang telah ditemukan host, lalu memanggil `daftarRiwayatVersiNAS`.

Contoh bentuk objek (fungsi implementasi tetap milik host):

```ts
window.nusantaraOS = {
  nas: {
    versiKontrak: 1,
    platform: 'pc-x86_64',
    bacaKatalog: async () => hasilKatalog,
    bacaAplikasiTerpasang: async () => hasilInventaris,
    periksaKesehatan: async () => hasilKesehatan,
    bacaRiwayatVersi: async (idAplikasi) => hasilRiwayat,
  },
};
```

## Ketentuan keamanan

1. Host menentukan direktori katalog dan instalasi dari konfigurasi internal. UI tidak boleh mengirim jalur filesystem arbitrer.
2. Host menjalankan pemindaian pada proses native tepercaya dan hanya mengembalikan metadata/temuan yang diperlukan UI.
3. Kunci publik tepercaya dan kebijakan wajib tanda tangan ditetapkan oleh host, bukan input bebas halaman web.
4. Adapter versi 1 hanya read-only. Tidak ada install, uninstall, update, restore, atau execute.
5. Jangan menganggap paket bertanda tangan sebagai tepercaya kecuali verifikasi memakai kunci publik yang memang telah dipercaya.
6. Jangan mengekspos API ini ke konten web pihak ketiga atau origin yang tidak dipercaya.

Operasi tulis harus dirancang sebagai kontrak terpisah dengan otorisasi pengguna, validasi ulang target/ABI, konfirmasi izin, staging, audit, dan pemulihan transaksi. UI tidak boleh menganggap operasi berhasil sebelum host mengembalikan hasil sukses.
