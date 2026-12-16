# Fase 382 — Bootstrap Injeksi Host API v1

## Tujuan
Menyediakan satu primitive pemasangan Host API v1 ke objek jembatan renderer yang disediakan oleh runtime desktop tepercaya.

## Perubahan
- `src/host/pasang-host-api-v1.ts` memasang API dengan properti `nusantaraNative`.
- Pemasangan menolak target yang sudah memiliki properti tersebut, termasuk properti warisan.
- Properti dibuat enumerable, tidak dapat ditulis ulang, dan tidak dapat dikonfigurasi.
- API harus memiliki versi 1 dan layanan inventaris aplikasi yang valid.
- Pemeriksaan identitas API disediakan untuk bootstrap dan pengujian.

## Batasan penting
Fase ini **belum** membuat preload, IPC, WebView, atau executable desktop. Fungsi pemasangan harus dipanggil dari bootstrap/preload yang benar-benar tepercaya setelah host menyusun layanan. Tidak ada klaim bahwa `window.nusantaraNative` sudah tersedia pada bundel desktop yang dipaketkan. Host Linux GTK saat ini adalah jendela native sederhana dan belum memiliki renderer WebView yang terhubung.

## Keamanan
- Tidak mengganti jembatan yang sudah ada.
- Tidak menerima nama fungsi, perintah shell, atau jalur sistem dari renderer.
- Gagal memasang pada target yang tidak dapat dimodifikasi.
- Pengujian memakai target JavaScript tiruan; bukan pengujian perangkat desktop fisik.
