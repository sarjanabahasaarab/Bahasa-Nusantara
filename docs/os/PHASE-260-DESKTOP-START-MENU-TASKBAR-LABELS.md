# Phase 260 — Label Start Menu dan area launcher Taskbar

## Tujuan
Menghubungkan primitive teks Phase 259 ke shell desktop, memberi identitas visual launcher, dan menghilangkan tumpang tindih area klik launcher dengan tombol jendela.

## Perubahan
- Start Menu menggambar label BERKAS, PERAMBAN, EDITOR, TERMINAL, dan PENGATURAN memakai renderer teks native 5×7.
- Setiap tile memperoleh penanda visual geometris sederhana dari perintah persegi panjang compositor.
- Kapasitas perintah Start Menu dan shell dihitung ulang untuk menampung rentang glyph dengan batas maksimum tetap.
- Taskbar menggambar tanda launcher tiga bagian dan mencadangkan area kiri 48 piksel.
- Tombol jendela dimulai setelah area launcher; hit testing memakai geometri yang sama agar area visual dan klik konsisten.

## Pengujian
Workflow Phase 260 mengompilasi seluruh dependensi shell dengan C11, `-Wall -Wextra -Werror -pedantic`, lalu menguji label glyph, penanda launcher, buka/tutup menu, aktivasi taskbar, dan batas buffer.

## Batasan
- Metadata judul aplikasi/jendela belum ditambahkan ke Window Manager; tombol taskbar masih berupa indikator jendela aktif/minimized, bukan judul aplikasi.
- Ikon tile masih berupa penanda geometris, bukan paket ikon vektor penuh.
- Belum divalidasi pada framebuffer perangkat ARM64 fisik.
