# Phase 273 — Jendela Pengelola Berkas Native

## Perubahan
- Menambahkan scene jendela Pengelola Berkas untuk renderer framebuffer ARM64.
- Menampilkan bilah judul dan kontrol jendela, navigasi kembali/maju/naik, lokasi saat ini, dan bidang pencarian visual.
- Menambahkan sidebar Beranda, Dokumen, Unduhan, Gambar, serta ringkasan perangkat penyimpanan.
- Menampilkan enam ubin lokasi/folder dengan glyph berbeda dan status contoh pada bagian bawah.
- Menambahkan pengujian geometri, jumlah perintah gambar, serta validasi dimensi dan argumen.

## Batasan yang dinyatakan
- Ini adalah scene antarmuka native, bukan implementasi filesystem.
- Path hanya ditampilkan; belum ada operasi buka folder, baca/tulis, salin, pindah, hapus, mount, atau deteksi kapasitas perangkat.
- Kontrol jendela dan bidang pencarian belum terhubung ke event/input dispatcher.
- Renderer masih memakai persegi panjang opak dan teks bitmap; blur, transparansi, sudut membulat, dan ikon SVG/PNG belum tersedia.
- Label status enam lokasi adalah data demo, bukan hasil pemindaian disk.

## Validasi
Pengujian native Phase 270 diperluas untuk memeriksa scene File Manager pada resolusi 1280×800 serta menolak resolusi dan argumen yang tidak valid. CI harus lulus sebelum perubahan dianggap siap digabungkan.
