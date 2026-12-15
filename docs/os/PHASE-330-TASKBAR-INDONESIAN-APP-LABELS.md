# Phase 330 — Label Aplikasi Bilah Tugas Berbahasa Indonesia

## Tujuan
Menyediakan nama tampilan bawaan aplikasi inti yang konsisten dan berbahasa Indonesia, tanpa mengubah judul khusus yang ditetapkan aplikasi.

## Label bawaan
- Berkas: BERKAS
- Peramban: PERAMBAN
- Editor: EDITOR
- Terminal: TERMINAL
- Setelan: SETELAN
- Aplikasi yang belum dikenali: APLIKASI

## Perubahan teknis
- Fungsi label aplikasi dijadikan API publik kecil agar komponen shell lain dapat memakai nama yang sama.
- Label Peramban dan Terminal tidak lagi memakai singkatan bahasa Inggris.
- Judul jendela khusus tetap memiliki prioritas di atas label bawaan.

## Pengujian
Uji memastikan keenam hasil label, termasuk fallback aplikasi yang belum dikenali. Workflow Clang dengan peringatan ketat dan sanitizer memvalidasi kompilasi serta pengujian.
