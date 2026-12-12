# Phase 248 — Koordinator Runtime Desktop ARM64

## Tujuan
Menyatukan pengelola jendela dan router input ke satu lapisan runtime agar loop utama desktop memiliki titik masuk konsisten untuk menerima kejadian, memproses antrean secara terbatas, dan mengetahui kapan tampilan perlu digambar ulang.

## Implementasi
- Inisialisasi pengelola jendela dan router input berkapasitas tetap.
- Menerima kejadian pointer/keyboard yang sudah dinormalisasi.
- Memproses maksimal sejumlah kejadian per pemanggilan (bounded pump).
- Menghitung siklus pump dan kejadian yang dikonsumsi dengan saturasi untuk mencegah overflow.
- Menyediakan penanda gambar ulang yang dapat diambil satu kali.

## Batasan
Modul ini bukan driver perangkat keras dan tidak membaca keyboard, mouse, USB HID, Bluetooth, atau layar sentuh secara langsung. Driver/adapter harus mengubah masukan perangkat menjadi kejadian router. Pemanggil tetap bertanggung jawab menjalankan loop utama, melakukan render melalui API renderer/session yang sudah ada, dan menserialisasi akses. Desktop belum dinyatakan interaktif pada perangkat fisik.

## Pengujian
Workflow Phase 248 mengompilasi modul dan pengujian native dengan C11 serta peringatan ketat (-Wall -Wextra -Werror -pedantic), lalu menguji inisialisasi, antrean, pump, shortcut maksimalkan jendela, dan permintaan gambar ulang.
