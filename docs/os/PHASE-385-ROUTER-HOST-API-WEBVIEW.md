# Fase 385 — Router Host API v1 pada WebView

## Tujuan
Menyediakan jalur RPC terbatas dari renderer WebView menuju Host API v1 yang dipasang oleh bootstrap host tepercaya.

## Perubahan
- Menambahkan router `jalankanPermintaanHostAPIV1` dengan daftar metode yang diizinkan.
- Mendukung `aplikasi.listar()`, `pengaturan.bacaKapabilitas()`, `pengaturan.baca(kunci)`, dan `pengaturan.terapkan(kunci, nilai)`.
- Memvalidasi ID korelasi, jumlah argumen, nama layanan/metode, kunci pengaturan, serta nilai primitif.
- Mengirim respons berkorelasi langsung ke koneksi WebSocket peminta; pesan host tidak disiarkan ke klien lain.
- Menambahkan `pasangHostAPIv1()` pada server WebView agar bootstrap tepercaya dapat memasang API dan mengumumkan kapabilitas yang tersedia.
- Renderer menerbitkan `window.nusantaraNative` hanya setelah menerima status layanan dari host. Panggilan memakai batas waktu 15 detik dan menolak saat koneksi terputus.
- Menambahkan uji unit router untuk jalur berhasil, metode tidak dikenal, kunci traversal, nilai objek bebas, ID invalid, dan host yang tidak tersedia.

## Keamanan dan batasan
- Tidak ada pemanggilan properti/metode arbitrer, shell, atau akses filesystem dari renderer.
- Layanan Pengaturan hanya muncul jika host menyediakannya.
- Layanan NAS belum diterbitkan melalui RPC ini.
- Executable desktop tetap harus memanggil `server.pasangHostAPIv1(buatHostAPIv1(...))` dari bootstrap tepercaya. Perubahan ini menyediakan titik integrasi dan jalur RPC, bukan klaim bahwa executable Linux/Windows/macOS sudah memanggilnya.
- CI otomatis bukan pengganti uji interaksi pada desktop fisik.
