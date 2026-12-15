# Fase 332 — Kontrak Layanan Pengaturan Native

## Tujuan
Menyediakan batas API yang konsisten antara antarmuka Pengaturan desktop dan layanan sistem native.

## Pengaturan yang dicakup
Wi-Fi, Bluetooth, volume, kunci layar, notifikasi, skala tampilan, dan nama pengguna.

## Kontrak
- Adapter menyediakan daftar kapabilitas, operasi baca, operasi terapkan, dan langganan perubahan opsional.
- Layanan memeriksa kapabilitas sebelum membaca atau menerapkan perubahan.
- Nilai diperiksa berdasarkan tipe dan rentang yang diizinkan.
- Kegagalan dikembalikan sebagai status terstruktur: tidak didukung, nilai tidak valid, atau layanan gagal.
- Tanpa adapter native, layanan secara eksplisit mengembalikan TIDAK_DIDUKUNG; tidak ada klaim bahwa perangkat keras telah berubah.

## Batas fase
Fase ini menetapkan kontrak dan pengujian adapter tiruan. Belum ada driver Wi-Fi/Bluetooth, pengendali audio, pengelola akun, atau daemon native yang dihubungkan.

## Pengujian
`npx tsx pengujian/desktop/uji_layanan_pengaturan_fase332.ts`
