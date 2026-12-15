# Standar Kontribusi MSM OS

## 1. Prinsip wajib

- Kerjakan satu subsistem atau satu masalah dalam satu Pull Request.
- Jangan push langsung ke `main`.
- Jangan mengubah, menghapus, atau memformat ulang file milik pekerjaan aktif kontributor lain tanpa koordinasi.
- Sebelum mulai, periksa branch, PR, issue, workflow, dan riwayat commit yang berkaitan.
- Pertahankan API, ABI, format paket, dan tata bahasa yang sudah dipublikasikan kecuali ada proposal perubahan.
- Jangan menyatakan pekerjaan selesai tanpa bukti pengujian.
- Semua dokumentasi untuk pengguna dan pengembang mengutamakan Bahasa Indonesia.

## 2. Alur kontribusi

1. Buat atau pilih issue yang menjelaskan masalah dan kriteria penerimaan.
2. Periksa apakah subsistem sedang dikerjakan pada branch/PR lain.
3. Tulis proposal desain untuk perubahan lintas modul, ABI, kernel, bahasa, format berkas, keamanan, atau lisensi.
4. Buat branch kerja dari commit dasar yang diketahui.
5. Implementasikan perubahan sekecil mungkin.
6. Tambahkan pengujian positif, negatif, batas, dan regresi.
7. Jalankan pemeriksaan lokal yang relevan.
8. Perbarui dokumentasi, peta status, dan catatan perubahan.
9. Buka Pull Request dengan ringkasan, risiko, bukti uji, dan daftar file.
10. Tanggapi review dan tunggu persetujuan sebelum merge.

## 3. Penamaan branch

Gunakan pola:
- `fitur/<subsistem>-<ringkas>`
- `perbaikan/<subsistem>-<ringkas>`
- `uji/<subsistem>-<ringkas>`
- `dokumentasi/<topik>-<ringkas>`
- `audit/<ruang-lingkup>-<tanggal>`

Hindari branch generik seperti `work`, `final`, atau `update`.

## 4. Standar commit

Gunakan format `<jenis>(<ruang-lingkup>): <uraian>`:
- `fitur(kernel): tambah validasi peta memori`
- `perbaikan(bahasa): cegah parser menerima token akhir ganda`
- `uji(boot): tambah uji regresi jalur UEFI`
- `dokumentasi(arsitektur): jelaskan batas ABI`
- `refaktor(driver): pisahkan enumerasi PCI`
- `pemeliharaan(ci): kunci versi perkakas`

## 5. Gerbang pemeriksaan kode

Setiap PR harus melaporkan pemeriksaan yang relevan:
- Konsistensi format, lint, pemeriksaan tipe, dan kompilasi.
- Uji unit dan integrasi subsistem.
- Build bersih dari checkout baru.
- Analisis statis dan pemeriksaan dependensi.
- Pemindaian rahasia dan lisensi.
- Pengujian fuzz/property untuk parser, format berkas, protokol, dan input tak tepercaya jika relevan.
- QEMU/emulator dengan konfigurasi, log, timeout, dan exit code yang disimpan.
- Uji perangkat fisik bila klaim menyangkut perangkat fisik.

Tidak semua PR perlu menjalankan seluruh matriks perangkat, tetapi harus menyebutkan alasan cakupan pengujian yang dipilih.

## 6. Klasifikasi hasil

- **LULUS:** seluruh kriteria PR dan tes wajib berhasil.
- **GAGAL:** ditemukan regresi atau kriteria penerimaan tidak terpenuhi.
- **TERBLOKIR:** pengujian tidak dapat dijalankan karena alat/perangkat/layanan tidak tersedia.
- **BELUM DIVERIFIKASI:** kode tersedia tetapi belum ada bukti pengujian yang cukup.
- **SIMULASI:** hanya dibuktikan melalui mock/simulator, bukan perangkat target nyata.

Kegagalan dan tes yang dilewati tidak boleh disembunyikan.

## 7. Peninjauan keamanan tambahan

Perubahan pada kernel, driver, boot, memori, syscall, kriptografi, pembaruan, paket, autentikasi, dan kompatibilitas wajib ditinjau dari:
- validasi input dan batas integer;
- pointer, panjang buffer, alignment, dan lifetime;
- hak istimewa dan isolasi;
- race condition, deadlock, dan kondisi kegagalan;
- penggunaan sumber acak kriptografis;
- integritas dan autentikasi artefak;
- lisensi dan asal komponen.

## 8. Format deskripsi Pull Request

Setiap PR minimal menjawab:
- Masalah apa yang diselesaikan?
- Mengapa perubahan ini diperlukan?
- Subsistem dan file apa yang terdampak?
- Apakah ada perubahan ABI/API/tata bahasa/format?
- Risiko keamanan dan kompatibilitas apa yang muncul?
- Tes apa yang dijalankan dan hasilnya?
- Apa yang belum diuji?
- Apakah dokumentasi dan matriks status diperbarui?

## 9. Larangan

- Mengklaim QEMU sebagai bukti kompatibilitas semua perangkat fisik.
- Mengklaim dukungan Windows/Linux/macOS/Android hanya karena toolchain berjalan di CI sistem tersebut.
- Mengklaim kode TypeScript simulasi sebagai kode kernel freestanding.
- Mengubah lisensi atau memasukkan dependensi tanpa pemeriksaan.
- Menambahkan kredensial, token, sertifikat privat, atau rahasia ke Git.
- Menggabungkan perubahan besar tanpa tes dan review.
