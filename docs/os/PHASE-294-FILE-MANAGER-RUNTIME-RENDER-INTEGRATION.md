# Fase 294 — Integrasi Renderer Runtime Pengelola Berkas

## Perubahan
- Renderer jendela desktop kini memiliki API binding untuk controller, selection state, dan scroll state Pengelola Berkas.
- Saat state diikat, scene dasar Pengelola Berkas diikuti oleh grid dinamis dan scrollbar melalui adapter compositor Fase 293.
- Seluruh perintah tetap memakai koordinat lokal jendela sebelum renderer menerapkan offset posisi jendela.
- Binding dapat dilepas dengan mengirim tiga pointer NULL; binding parsial ditolak.
- State yang diikat harus tetap hidup selama renderer digunakan. Akses renderer masih diserialisasi oleh runtime.
- Menambahkan uji integrasi yang memverifikasi layer item dinamis muncul saat state terikat dan hilang setelah binding dilepas.

## Cara runtime memakai API
1. Inisialisasi controller, interaction, dan scroll state.
2. Sinkronkan scroll state dengan ukuran viewport dan jumlah item terkini.
3. Panggil `nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(&controller, &interaction, &scroll)`.
4. Jalankan renderer desktop seperti biasa.
5. Saat aplikasi ditutup, lepaskan binding dengan tiga pointer NULL.

## Batasan yang masih ada
- Binding bersifat singleton karena desain runtime saat ini hanya menampilkan satu model Pengelola Berkas aktif. Dukungan beberapa jendela File Manager membutuhkan registry per-window.
- Buffer layer tambahan dibatasi 512 perintah di atas scene dasar. Jika grid yang terlihat membutuhkan lebih banyak perintah, renderer menolak scene alih-alih menulis melewati buffer.
- Runtime pemilik state harus memperbarui daftar item dan scroll state setelah navigasi/operasi; sinkronisasi otomatis ke VFS belum tersedia.
- Operasi masih memodifikasi metadata RAM, bukan byte file di media penyimpanan.
- Pengujian GitHub Actions harus lulus sebelum PR dapat dinyatakan tervalidasi.
