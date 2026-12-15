# Phase 173 — Konteks Layanan Syscall Independen

Status: implementasi API dan pengujian; menunggu CI.

## Tujuan

Menghilangkan ketergantungan jalur syscall terpadu pada pasangan konfigurasi global `active_ops` / `active`. Setiap layanan syscall sekarang dapat memiliki objek konteks sendiri yang disiapkan oleh pemiliknya.

## Perubahan

- Menambahkan `nusantara_arm64_user_syscall_service_t`, yang menyimpan salinan operasi syscall dan status inisialisasi.
- Menambahkan `nusantara_arm64_user_syscall_service_prepare()` untuk menyiapkan objek layanan independen.
- Menambahkan `nusantara_arm64_user_syscall_service_handle()` sebagai handler yang menggunakan konteks layanan yang diberikan router.
- Memisahkan logika validasi dan dispatch syscall agar API layanan baru dan adaptor lama memakai implementasi yang sama.
- Mempertahankan API `prepare()`, `context()`, dan `init()` lama sebagai adaptor kompatibilitas single-core; API lama masih memakai state global.
- Memigrasikan integrasi Phase 172 ke objek layanan syscall eksplisit.
- Memperluas uji Phase 106 untuk membuat dua layanan berbeda dan membuktikan callback/counter masing-masing tidak tertukar.
- Menambahkan eksekusi uji layanan independen ke workflow ARM64.

## Aturan penggunaan

Kernel terpadu harus menggunakan objek `nusantara_arm64_user_syscall_service_t` dengan masa hidup stabil selama handler dapat dipanggil. Setelah disiapkan, jangan memodifikasi `ops` atau membebaskan objek layanan ketika CPU masih dapat menjalankan dispatch.

API kompatibilitas global hanya untuk fixture lama dan mode single-core. API tersebut belum boleh dipakai sebagai dasar klaim SMP.

## Batasan

Phase 173 belum mengimplementasikan tabel per-CPU, accessor identitas CPU, publikasi state atomik, startup CPU sekunder, atau pengujian QEMU SMP. Dua objek layanan dalam host test membuktikan isolasi konteks API, bukan eksekusi paralel multi-CPU.

## Kriteria lulus CI

- Uji syscall independen menampilkan `Phase 173 ARM64 isolated syscall service contexts: PASS`.
- Integrasi IRQ + SVC Phase 172 tetap lulus.
- Kompilasi silang AArch64 untuk sumber terkait lulus dengan peringatan diperlakukan sebagai galat.
