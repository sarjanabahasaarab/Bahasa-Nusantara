# Audit Awal Repositori untuk Transisi MSM OS

- **Tanggal inspeksi:** 16 Desember 2026
- **Repositori:** `sarjanabahasaarab/Bahasa-Nusantara`
- **Cabang dasar yang diperiksa:** `main`
- **Commit dasar:** `190ac78931a9af81c0cf14fa693e76aff53ef885`
- **Jenis pemeriksaan:** inspeksi metadata, pohon Git, dokumentasi, konfigurasi paket, cabang, dan PR. Ini bukan eksekusi build/test lokal.

## 1. Temuan faktual

1. Repositori publik berisi proyek yang saat ini bernama **NUSANTARA OS**, deskripsi GitHub menyebut bahasa pemrograman 100% Bahasa Indonesia, dan cabang utama adalah `main`.
2. Pohon repositori berisi ribuan entri (3.726 pada inspeksi ini), dokumentasi bahasa, compiler/toolchain, folder `os-mandiri/`, `native/`, `pengujian/`, `artifacts/`, dan ratusan workflow.
3. README menyatakan kernel NUSANTARA tidak menggunakan Linux, Windows, atau macOS sebagai kernel induk; Bahasa NUSANTARA menjadi bahasa resmi/toolchain proyek.
4. Dokumentasi arsitektur menyebut x86-64 dan ARM64. Dokumen arsitektur kernel menyebut mode freestanding dan rancangan kernel x86-64.
5. Roadmap sudah memiliki fase jauh di atas Phase 50. Nomor fase bukan bukti bahwa setiap fitur telah selesai atau tersertifikasi.
6. `TATA-KELOLA.md` menyatakan audit sebelumnya menemukan cabang `main` belum terlindungi dan belum ada ruleset. Pengaturan administrasi terkini belum diverifikasi dalam inspeksi ini.
7. `KONTRIBUSI.md` yang ada sudah mewajibkan PR, review, tes, dan dokumentasi; standar MSM OS pada dokumen ini memperluas prinsip tersebut untuk subsistem kernel dan perangkat.
8. `LISENSI` yang dirujuk proyek menyatakan Apache License 2.0. Dokumen ini tidak mengubah lisensi.
9. Pada saat inspeksi terdapat PR terbuka, termasuk pekerjaan hash paket native dan perbaikan kernel/ARM64. Perubahan baru harus menghindari file dan subsistem yang sedang dikerjakan.

## 2. Risiko dan tindakan

| Risiko | Dampak | Tindakan |
|---|---|---|
| Nama produk NUSANTARA dan identitas baru MSM belum diselaraskan | Dokumentasi dan branding bertentangan | Buat keputusan migrasi identitas terpisah; jangan rename massal |
| Struktur repositori sudah besar | Duplikasi dan regresi saat pemindahan | Inventaris dependensi dan migrasi satu subsistem per PR |
| Banyak fase/workflow paralel | Konflik antar-kontributor | Cek PR, branch, dan pemilik file sebelum implementasi |
| Bukti fase historis berbeda tanggal | Klaim status tidak akurat | Rekonsiliasi status berdasarkan commit dan workflow terkini |
| Model OS TypeScript dapat tertukar dengan kernel native | Klaim kemandirian berlebihan | Klasifikasikan source: model, simulasi, generator biner, atau kode freestanding |
| ARM64 sudah memiliki banyak pekerjaan | Prioritas x86-64 dapat terpecah | Bekukan penambahan fitur ARM64 baru kecuali perbaikan kritis; stabilkan gerbang x86-64 |
| Aturan branch protection belum dibuktikan aktif | Risiko merge tanpa review | Minta pemilik repo memverifikasi pengaturan GitHub |

## 3. Audit teknis berikutnya

Urutan pemeriksaan wajib:
1. Dapatkan commit SHA terbaru dan status semua PR yang aktif.
2. Inventaris semua entry point boot x86-64, linker script, toolchain, kernel ELF, ISO, dan workflow QEMU.
3. Telusuri jalur build dari source hingga ELF/ISO; pastikan tidak menggunakan artefak usang.
4. Klasifikasikan setiap modul kernel sebagai kode freestanding, generator kode mesin, model TypeScript, simulasi, atau tes.
5. Jalankan clean install, lint/typecheck, build, suite bahasa, suite kernel, build ISO, dan QEMU pada runner yang memiliki seluruh dependensi.
6. Cocokkan setiap tes dengan fase/fitur dan simpan log, konfigurasi, commit SHA, workflow run, serta checksum.
7. Periksa keamanan, lisensi, dependensi, secret scanning, dan provenance artefak.
8. Terbitkan matriks status: LULUS, GAGAL, TERBLOKIR, BELUM DIVERIFIKASI, atau SIMULASI.

## 4. Batas audit ini

Tidak ada klaim bahwa kernel berhasil dibangun, ISO berhasil dibuat, QEMU berhasil boot, seluruh pengujian lulus, atau perangkat fisik didukung oleh inspeksi dokumentasi ini. Bukti tersebut harus dihasilkan pada tahap audit eksekusi dan dikaitkan ke commit yang diuji.
