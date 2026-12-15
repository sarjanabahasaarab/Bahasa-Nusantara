# Fase 372 — Dialog Konfirmasi Pemulihan Arsip melalui OS

## Implementasi
Adapter `audit-paket-nas-native-confirmation-os.ts` menyediakan dialog:
- Windows: PowerShell STA + Windows Forms dengan tombol Bahasa Indonesia.
- Linux: dialog Zenity; jika tidak tersedia atau lingkungan headless, pemulihan ditolak.
- macOS: dialog sistem melalui AppleScript/osascript.
- Semua proses dipanggil tanpa shell, memakai argumen terpisah, batas waktu, dan ukuran keluaran terbatas.

Dialog menampilkan nama arsip, SHA-256, ukuran byte, status enkripsi, serta pilihan Pulihkan arsip/Batal. Hanya pilihan setuju yang mengembalikan `true`. Kegagalan, pembatalan, timeout, platform tidak dikenal, atau utilitas tidak tersedia menghasilkan `false`.

## Integrasi host
`buatHostPaketNAS` menggunakan binding yang disuntikkan executable jika tersedia; jika tidak, ia membuat adapter OS berdasarkan platform proses host. Pada server/headless, adapter gagal tertutup. Executable tetap harus menjalankan proses host pada sesi desktop interaktif pengguna.

## Batas verifikasi
Pengujian fase ini memeriksa pemilihan perintah dan kebijakan fail-closed dengan runner tiruan. CI Linux tidak membuktikan dialog Windows/macOS/Linux benar-benar tampil. Validasi UI nyata tetap memerlukan pengujian manual pada sesi desktop tiap OS; Zenity harus terpasang pada Linux.
