# Phase 278 — Penghubung Aksi Antarmuka Pengelola Berkas

## Implementasi
- Menambahkan controller antarmuka yang menampilkan daftar entri direktori dari metadata store.
- Mendukung pemilihan entri berdasarkan indeks tampilan.
- Menghubungkan aksi UI ke fungsi salin, pindah, ganti nama, dan hapus dari Phase 277.
- Memperbarui daftar setelah aksi berhasil dan membersihkan pilihan lama agar indeks tidak menunjuk entri usang.
- Memperbaiki deklarasi API yang sebelumnya tersimpan sebagai karakter escape literal pada header operasi.

## Kontrak penggunaan
Renderer dan pengendali klik dapat memanggil `controller_select_v1` saat item dipilih, kemudian `controller_dispatch_v1` untuk aksi toolbar/menu konteks. Salin/pindah menerima direktori tujuan; ganti nama menerima nama baru; hapus tidak memerlukan parameter tambahan.

## Batasan
Controller ini merupakan lapisan model/penghubung aksi C, belum mengubah renderer ARM64 menjadi sistem jendela interaktif penuh dan belum mendaftarkan event mouse/keyboard secara langsung. Data tetap metadata RAM sementara; operasi belum menyalin byte file pada disk atau penyimpanan Android. Belum ada dialog konfirmasi hapus, clipboard, undo, izin, atau penghapusan direktori.

## Validasi
Workflow mengompilasi C11 dengan peringatan ketat dan AddressSanitizer/UndefinedBehaviorSanitizer. Pengujian mencakup pemilihan, salin, pindah, ganti nama, hapus, penyegaran daftar, indeks tidak sah, aksi tidak dikenal, dan direktori tidak ditemukan.
