# Fase 391 — Host desktop Linux WebKitGTK dengan jembatan Pengaturan native

## Implementasi
Fase ini menambahkan executable C GTK3 + WebKitGTK 4.1 yang memuat UI NUSANTARA dari URI paket lokal `file:///` atau server loopback `http://127.0.0.1:` / `http://localhost:`. Navigasi ke origin lain ditolak. Jembatan JavaScript ditanamkan pada frame utama sebelum aplikasi UI berjalan.

Jembatan menyediakan `window.nusantaraNative.versiApi = 1` dan layanan Pengaturan:
- `bacaKapabilitas()`
- `baca(kunci)`
- `terapkan(kunci, nilai)`

Host native hanya menerima kunci Wi-Fi, Bluetooth, dan volume. Utilitas dipanggil melalui argv tetap dan tanpa shell:
- `nmcli radio wifi [on|off]`
- `bluetoothctl [show|power on|off]`
- `wpctl [get-volume|set-volume]`

Tidak ada nama executable, path, atau argumen bebas dari renderer. Kapabilitas diterbitkan berdasarkan pembacaan perangkat/layanan yang berhasil. Perubahan dibaca ulang untuk verifikasi. Akses perangkat tetap mengikuti izin pengguna OS dan kebijakan layanan Linux.

## Build
Di Debian/Ubuntu yang menyediakan paket WebKitGTK 4.1:

```sh
sudo apt-get install build-essential pkg-config libgtk-3-dev libwebkit2gtk-4.1-dev libjson-glib-dev
sh native/desktop/linux/build.sh
```

Jalankan dengan URI UI yang sudah dibangun, misalnya:

```sh
build/linux-webkit/nusantara-webkit-host file:///opt/nusantara/ui/dist/index.html
```

Untuk mode pengembangan, jalankan server UI pada loopback lalu berikan URI loopback sebagai argumen.

## Batasan yang dinyatakan
- Ini host native Linux. Host Windows WebView2 dan macOS WKWebView belum dibuat dalam fase ini.
- Backend hanya mencakup Wi-Fi, Bluetooth, dan volume. Kunci layar, notifikasi, skala layar, DNS, antivirus, dan driver tidak diaktifkan oleh perubahan ini.
- Pengujian CI build/smoke tidak membuktikan kontrol radio pada perangkat fisik; uji manual diperlukan pada mesin Linux dengan NetworkManager, BlueZ, PipeWire/WirePlumber, dan desktop session.
- URI yang dimuat harus merupakan paket UI NUSANTARA tepercaya; host menolak navigasi ke situs luar.
