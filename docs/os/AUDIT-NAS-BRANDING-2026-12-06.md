# Audit Paket .NAS dan Identitas Visual NUSANTARA OS

Tanggal audit: 6 Desember 2026  
Basis pemeriksaan: cabang `main` pada saat audit  
Ruang lingkup: kode sumber, aset repositori, dokumentasi, dan skrip pengujian. Audit ini tidak mengklaim pengujian perangkat fisik atau boot ISO nyata.

## Ringkasan status

| Area | Status | Bukti / batasan |
|---|---|---|
| Kontainer `.NAS` ZIP v1 | TERSEDIA | `src/paket/nas.ts`: manifest, target/ABI, daftar berkas, SHA-256, batas jumlah/ukuran, pemeriksaan jalur, pembuatan dan ekstraksi |
| Pemeriksaan paket | TERSEDIA | Validasi manifest, integritas isi, entri arsip, serta tanda tangan bila diminta |
| Tanda tangan penerbit | TERSEDIA | Ed25519 dan sidik jari kunci di `src/paket/nas-signature.ts`; kepercayaan tetap bergantung pada kunci publik tepercaya dari luar paket |
| Pasang dan hapus | TERSEDIA DENGAN BATASAN | Instalasi staging dan rename; penghapusan memerlukan manifest yang dikenali. Belum ada pengelola pembaruan atomik/rollback versi |
| Runtime sumber NUSANTARA | TERSEDIA TERBATAS | `src/paket/nas-interpreter-runtime.ts` menjalankan titik masuk `.nusantara` dengan interpreter; bukan eksekutor native |
| Kontrak runtime host | TERSEDIA | Verifikasi tanda tangan, ABI, hash, target, dan persetujuan izin sebelum adaptor dipanggil |
| Eksekusi biner native PC | BELUM TERBUKTI / BELUM TERSEDIA SEBAGAI ADAPTOR NAS | Target `pc-x86_64` dan `pc-arm64` dalam manifest bukan bukti bahwa runtime NAS native telah tersedia |
| Eksekusi Android APK dari NAS | BELUM TERSEDIA | Target `mobile-arm64` dan ABI deklaratif bukan konversi atau kompatibilitas APK. Belum ada adaptor NAS-ke-Android yang terbukti |
| Kapabilitas proses NAS | PARSIAL | Jembatan kapabilitas proses saat ini membatasi dukungan nyata pada izin filesystem; jaringan/perangkat ditolak sampai syscall dan adaptor tersedia |
| Pembaruan, rollback, toko aplikasi | BELUM TERSEDIA | Belum ada alur versi terpasang, transaksi upgrade, rollback, repository/index bertanda tangan, atau store NAS yang lengkap |

## Rincian paket .NAS

### Yang sudah ada

- Ekstensi paket `.nas` dan format kontainer ZIP versi 1.
- `manifest.nas.json` berisi identitas, versi, target, ABI, titik masuk, izin, ukuran, dan hash SHA-256 setiap payload.
- Penolakan jalur absolut, traversal, duplikasi jalur, tautan simbolik, dan tipe berkas khusus ketika membuat paket.
- Pemeriksaan integritas dan kecocokan daftar entri arsip terhadap manifest.
- Tanda tangan penerbit Ed25519; pemeriksaan kepercayaan dapat mewajibkan kunci publik tepercaya.
- Pemasangan menggunakan snapshot paket yang sama untuk verifikasi dan ekstraksi, lalu memindahkan staging ke tujuan.
- Penghapusan direktori aplikasi yang memiliki manifest NAS yang dikenali.
- Perintah CLI berbahasa Indonesia tersedia untuk kemas, periksa-paket, pasang, hapus, buat-kunci-penerbit, dan tandatangani.
- Runtime sumber menggunakan interpreter NUSANTARA, snapshot payload, batas waktu/iterasi, serta pembatasan akses berkas dan modul berdasarkan izin.

### Batasan yang wajib dipertahankan dalam dokumentasi

1. `.NAS` sudah mempunyai fondasi format paket dan runtime sumber, tetapi belum boleh disebut sistem aplikasi universal yang selesai.
2. ABI dalam manifest adalah kontrak kompatibilitas, bukan bukti bahwa adaptor target telah tersedia.
3. Tanda tangan yang valid membuktikan integritas dan kepemilikan kunci, bukan reputasi penerbit. Kunci publik harus berasal dari sumber tepercaya.
4. Izin manifest bukan isolasi kernel. Izin jaringan, kamera, mikrofon, lokasi, dan notifikasi harus tetap ditolak sampai jalur native yang menegakkannya tersedia.
5. Runtime interpreter sumber bukan eksekusi ELF native, bukan Android APK, dan bukan sandbox proses kernel penuh.
6. Belum ditemukan subperintah pembaruan NAS dengan upgrade atomik dan rollback. Jangan menjanjikannya sebagai fitur tersedia.

## Audit identitas visual

### Aset master

- `assets/branding/nusantara-os-icon.jpg` — ikon resmi yang dipakai sebagai sumber identitas utama.
- `assets/branding/nusantara-os-logo.svg` — logo horizontal.
- `assets/branding/nusantara-os-boot.svg` — komposisi boot 16:9.
- `assets/branding/nusantara-os-mark.svg` — lambang vektor.
- Dokumentasi sumber: `docs/os/BRANDING-NUSANTARA-OS.md`.

### Integrasi yang ditemukan

- **ISO/GRUB x86-64:** `scripts/make-iso` menyalin ikon, logo, dan komposisi boot ke `/boot/branding/`; konfigurasi GRUB menggunakan ikon JPG sebagai latar grafis, dengan fallback konsol/serial.
- **Web/desktop shell:** `public/nusantara-os-mark.svg` digunakan oleh aplikasi utama dan metadata browser; uji branding fase 215 memeriksa referensi tersebut.
- **Android:** ikon foreground, adaptive icon XML, mipmap, dan splash screen native sudah ada. Berkas JPG Android memiliki SHA yang sama dengan ikon master repositori.
- **iOS:** terdapat aset lambang dan storyboard launch screen; skrip fase 217 memeriksa wiring Android/iOS.
- **Framebuffer awal:** renderer fase 218 dan renderer ARM64 fase 220 menggambar lambang prosedural pada framebuffer yang sudah dipetakan.

### Batasan integrasi ikon

- Uji `pengujian/os/uji_make_iso_branding_fase214.sh` menggunakan program `grub-mkrescue` tiruan. Uji ini memeriksa isi staging ISO dan konfigurasi GRUB, bukan boot ISO nyata.
- Renderer framebuffer awal menggambar ulang motif secara prosedural dan menyebut dirinya sebagai bentuk yang menggemakan lambang. Itu belum identik piksel demi piksel dengan aset JPG/SVG master.
- Renderer splash tidak menemukan atau memetakan framebuffer sendiri. Ia membutuhkan permukaan/framebuffer yang telah disiapkan lapisan boot sebelumnya.
- Keberadaan aset dan pemeriksaan teks tidak membuktikan tampilan yang sama pada semua perangkat fisik. Boot PC, ARM64, Android, dan iOS tetap memerlukan uji runtime/perangkat masing-masing.

## Tindak lanjut teknis

1. Tambahkan pengelola pembaruan NAS yang aman: validasi tanda tangan dan ABI versi baru, staging terpisah, penggantian atomik, pemulihan versi lama, dan uji kegagalan di setiap tahap.
2. Lengkapi adaptor eksekusi native NAS untuk PC x86-64 dan ARM64, termasuk integrasi loader, proses, syscall, sandbox, serta kebijakan izin.
3. Definisikan format payload Android yang benar-benar dapat dijalankan; jangan menyamakan paket NAS dengan APK.
4. Hubungkan registry/store NAS dengan metadata rilis dan kunci tepercaya, termasuk pencabutan kunci/penerbit.
5. Samakan implementasi renderer framebuffer dengan lambang master melalui aset/representasi yang dapat dipakai kernel, atau dokumentasikan secara jelas bila renderer awal tetap berupa motif sederhana.
6. Tambahkan uji boot ISO nyata di QEMU dan uji perangkat untuk PC/ARM64 serta Android. Pertahankan uji struktural sebagai pemeriksaan tambahan, bukan pengganti.
7. Buat satu pemeriksaan konsistensi aset yang memastikan hash sumber master sama dengan aset Android dan setiap paket distribusi menyertakan varian yang benar.

## Kesimpulan

Fondasi paket `.NAS` dan identitas visual sudah nyata berada di repositori. Namun, keduanya belum sepenuhnya selesai dalam arti produk: NAS belum memiliki eksekusi native universal, pembaruan/rollback dan store; ikon sudah dipasang di beberapa lapisan, tetapi splash framebuffer masih berupa gambar ulang prosedural dan boot ISO nyata belum dibuktikan oleh uji tiruan. Status di atas harus menjadi acuan agar roadmap berikutnya menutup celah tanpa mengulang fitur yang sudah ada.
