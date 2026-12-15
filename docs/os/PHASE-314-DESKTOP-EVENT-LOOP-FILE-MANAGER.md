# Fase 314 — Event Loop Desktop dan File Manager

## Implementasi
- Menyatukan antrean input desktop dan window manager dalam satu langkah event-loop berbatas.
- Memproses maksimal sejumlah event sesuai budget agar satu iterasi tidak menghabiskan antrean tanpa batas.
- Menghitung iterasi dan kegagalan input.
- Memantau jendela aplikasi Berkas yang dikelola lifecycle Fase 313.
- Jika jendela ditutup dari luar lifecycle, renderer dilepas dan status lifecycle dibersihkan agar tidak ada binding yatim.

## Batasan
- Ini adalah event-loop pump ARM64 yang dapat dipanggil scheduler desktop; belum menggantikan scheduler/kernel main loop.
- Event touch/wheel pada input router yang belum memiliki dispatch khusus tetap tidak melakukan aksi.
- Peluncuran aplikasi masih memakai API lifecycle Fase 313; pemetaan klik menu Mulai ke perintah launch menjadi tahap berikutnya.
- Driver USB HID/touch fisik dan pengujian perangkat nyata belum disertakan.

## Pengujian
Workflow menjalankan C11 dengan opsi peringatan ketat dan AddressSanitizer/UndefinedBehaviorSanitizer.
