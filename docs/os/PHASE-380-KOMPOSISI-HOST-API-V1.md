# Fase 380 — Komposisi Host API v1

## Tujuan
Menyediakan satu titik komposisi kontrak host yang konsisten untuk layanan Pengaturan, NAS, dan inventaris aplikasi.

## Implementasi
- `src/host/host-api-v1.ts` menghasilkan objek `HostAPIv1` dengan `versiApi: 1`.
- Layanan inventaris aplikasi dibentuk melalui factory Fase 379.
- Modul Pengaturan dan NAS hanya diteruskan jika executable host tepercaya menginjeksikannya.
- Objek API dan layanan inventaris dibekukan agar bentuk kontraknya tidak berubah setelah dibuat.
- Tidak ada dependensi Electron atau API browser di modul host ini.

## Batas integrasi
Ini adalah lapisan komposisi host, bukan preload/IPC yang sudah berjalan. Repositori saat ini belum memiliki entrypoint Electron/preload yang teridentifikasi untuk memanggil `contextBridge.exposeInMainWorld`. Karena itu fase ini tidak mengklaim bahwa `window.nusantaraNative` otomatis tersedia pada aplikasi desktop yang sedang berjalan. Langkah berikutnya adalah menghubungkan objek hasil factory ke executable/preload konkret dan menguji pada desktop nyata.

## Keamanan
- Renderer tidak diberi akses langsung ke `child_process`.
- Tidak ada parameter program, argumen, platform, atau jalur yang dikendalikan renderer.
- Backend Pengaturan/NAS harus dibuat dan diotorisasi oleh executable host tepercaya.
- Ketiadaan layanan opsional tidak diganti dengan implementasi tiruan.
