# Fase 342 — bootstrap host native paket NAS

## Tujuan

Menyediakan satu titik komposisi proses host untuk menghubungkan mesin paket Fase 341 dengan orkestrator keamanan Fase 340, dan mengekspos kontrak API v1 yang dipakai desktop.

## Komponen

- `buatHostPaketNAS` menyatukan mesin paket dan layanan host NAS.
- Token pratinjau dibuat dengan `node:crypto` pada proses host.
- Otorisasi administrator dan audit persisten wajib diinjeksi dari implementasi host.
- `status()` melaporkan apakah direktori aplikasi, trust store, dan audit persisten telah dikonfirmasi aman oleh host.
- Pengujian memakai mesin paket palsu yang diinjeksi hanya untuk menguji alur orkestrasi; bukan bukti pemasangan nyata.

## Batas dan syarat aktivasi

Modul ini bukan daemon atau executable OS. Host native harus memanggil factory ini, menyediakan dialog pemilih berkas native, otorisasi administrator yang benar-benar terikat ke OS, audit persisten yang tahan modifikasi, serta pemeriksaan ACL direktori aplikasi dan trust store. Sampai itu tersedia, status host tidak akan menyatakan layanan siap.

Renderer tidak diberi jalur filesystem maupun akses langsung ke operasi istimewa.
