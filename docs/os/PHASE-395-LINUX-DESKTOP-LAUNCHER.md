# Fase 395 — Peluncur desktop Linux dan pemasangan paket UI

## Yang ditambahkan

- `native/desktop/linux/launch.sh` menjalankan executable WebKitGTK yang dipasang berdampingan dengan launcher.
- UI dibaca dari lokasi paket tetap: `/usr/share/nusantara/ui/index.html`.
- URI `file://` dibuat dengan percent-encoding agar nama direktori yang mengandung spasi tetap benar.
- `native/desktop/linux/install.sh` memasang host, launcher, hasil UI Vite, dan entri menu desktop.
- `native/desktop/linux/nusantara.desktop` mendaftarkan NUSANTARA OS pada menu aplikasi Linux.
- Pengujian statis memeriksa lokasi UI tetap, pemeriksaan berkas, pemasangan, dan tidak adanya evaluasi perintah bebas.

## Cara membangun dan memasang

Dari akar repositori:

```sh
npm run build
sh native/desktop/linux/build.sh
sudo sh native/desktop/linux/install.sh
```

## Batasan

- Fase ini menambahkan peluncur dan pemasangan Linux, bukan integrasi semua API Host API v1.
- Kontrol Wi-Fi, Bluetooth, dan volume tetap menggunakan bridge native WebKitGTK yang telah ada dan hanya aktif bila backend sistem berhasil dibaca.
- Inventaris aplikasi, layanan NAS, DNS, antivirus, driver, dan kontrol keamanan lanjutan belum diterbitkan oleh host C ini.
- Build CI dan pemeriksaan statis tidak menggantikan uji pemasangan pada distribusi Linux nyata.
