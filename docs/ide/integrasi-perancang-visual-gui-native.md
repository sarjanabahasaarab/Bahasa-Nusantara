# Integrasi Perancang Visual dengan GUI Native

## Tujuan

Perancang Visual tidak lagi hanya menghasilkan komentar contoh. Generator kode menghasilkan program NUSANTARA yang menggunakan modul standar `gui` dan API widget yang sudah tersedia.

## Pemetaan komponen

| Komponen perancang | API GUI NUSANTARA |
|---|---|
| Teks | `ui.buatLabel(...)` |
| Tombol | `ui.buatTombol(..., fungsiAksi)` |
| Kolom masukan | `ui.buatInputTeks(...)` |
| Gambar | `ui.buatGambar(...)` |
| Kartu | `ui.buatKolom(...)` dengan label judul dan isi |

Program hasil generator membuat aplikasi, jendela, wadah tata letak, menambahkan widget ke pohon komponen, memasang konten jendela, lalu memanggil `aplikasi.jalankan()`. Tombol mendapat fungsi penangan klik yang dibuat otomatis.

## API runtime TypeScript

Modul `src/visual-builder/native-gui.ts` menyediakan `buatAplikasiDariProyekVisual`. Fungsi tersebut menghasilkan:
- objek `AplikasiGUI` dan `JendelaGUI`;
- akar `WadahWidget` dengan anak widget native;
- peta ID komponen visual ke objek widget;
- callback aksi tombol opsional yang menerima ID komponen dan data peristiwa GUI.

Pohon widget dapat diserialisasi melalui framework GUI dan diserahkan kepada adaptor platform yang sesuai. Modul `src/visual-builder/webview-host.ts` menyediakan `buatHostPratinjauVisual`, yang membuka pohon tersebut melalui `AdaptorDesktopWebviewServer` pada alamat loopback. Pemanggil memperoleh URL halaman jendela, dapat meminta pembaruan tampilan, lalu menutup host melalui `hentikan()`. Ini adalah host pratinjau berbasis renderer GUI, bukan paket aplikasi native mandiri.

## Perbaikan modul standar

Factory `ui.buatGambar` sekarang meneruskan teks alternatif, dimensi, gaya, dan ID ke konstruktor `GambarWidget` dengan urutan parameter yang benar.

## Pengujian

- `npm run test:visual-builder`: validasi model dan sumber NUSANTARA.
- `npm run test:visual-builder-native`: pemetaan model ke widget GUI, uji callback klik, dan HTTP render melalui host WebView loopback.
- `npm run test:visual-builder-image`: regresi factory gambar modul standar GUI.

Semua pengujian tersebut juga dimasukkan ke rangkaian `npm test`.

## Batasan yang masih berlaku

Pohon widget native dan callback dapat dibangun pada sisi framework. Eksekusi di perangkat nyata tetap memerlukan adaptor host yang tersedia, compiler/runtime yang sesuai, serta dukungan backend platform. Pratinjau React pada studio bukan bukti bahwa aplikasi hasil ekspor sudah berjalan di semua desktop dan ponsel. Sumber gambar harus menunjuk ke aset yang tersedia pada paket aplikasi.
