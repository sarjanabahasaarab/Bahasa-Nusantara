# Phase 281 — Input Pointer Pengelola Berkas

## Perubahan
- Hit-test koordinat layar untuk enam tile yang saat ini digambar scene dasar.
- Klik memilih item; mode additive mendukung multi-pilihan.
- Klik menu konteks menghasilkan aksi salin/pindah/ganti nama untuk ditangani pemanggil.
- Klik HAPUS hanya membuka konfirmasi; penghapusan baru terjadi setelah klik tombol HAPUS pada dialog.
- Klik BATAL menutup dialog tanpa mengubah metadata.
- Pengujian koordinat, alur batal/konfirmasi, dan workflow sanitizer.

## Kontrak integrasi
Platform input (mouse atau touch) memanggil nusantara_arm64_fm_pointer_release_v1 dengan koordinat layar. Pemanggil membaca event.result, event.action, dan event.item_index. COPY/MOVE/RENAME memerlukan dialog tujuan/nama pada tahap lanjutan; fungsi ini tidak mengeksekusi aksi tersebut.

## Batasan
- Dispatcher pointer generik belum terhubung ke driver mouse/touch atau loop input desktop secara otomatis.
- Hit-test saat ini cocok dengan enam tile demo Phase 273, bukan daftar dinamis/paginasi.
- Ukuran jendela diasumsikan sama dengan geometri scene File Manager saat ini.
- Metadata tetap berada di RAM; belum ada penyimpanan disk/FAT/Android.
