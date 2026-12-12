# Phase 248 — ARM64 Desktop Event Pump

## Hasil

- Menambahkan satu iterasi event pump yang terbatas (event_budget) dan tidak melakukan blocking.
- Menghubungkan antrean input Phase 247 dengan window manager melalui process_v1.
- Meminta redraw setelah setidaknya satu event dikonsumsi.
- Menyediakan callback redraw agar pemilik frame dapat memanggil renderer desktop yang sesuai.
- Jika callback tidak tersedia atau gagal, status redraw tetap tertunda; permintaan gambar tidak dibuang diam-diam.
- Melaporkan jumlah event, status dispatch, dan hasil render secara eksplisit.

## Batas integrasi

Modul ini adalah koordinator satu iterasi yang dapat diuji host-side. Modul ini belum menjadi loop kernel aktif saat boot dan belum membaca interrupt/perangkat secara langsung. Pengumpulan event dari USB HID, PS/2, Bluetooth, atau layar sentuh, penjadwalan frame/timer, sinkronisasi lintas CPU, serta callback renderer yang terikat ke sesi framebuffer boot masih merupakan pekerjaan lanjutan. Pemanggil wajib menserialisasi akses ke router dan window manager.

## Pengujian

pengujian/os/uji_arm64_desktop_event_pump_fase248.c menguji iterasi kosong, batas event per iterasi, perubahan fokus lewat Alt+Tab, redraw tertunda tanpa callback, kegagalan renderer, dan argumen tidak valid. Workflow Phase 248 mengompilasi dengan C11 strict warnings (-Wall -Wextra -Werror -pedantic).
