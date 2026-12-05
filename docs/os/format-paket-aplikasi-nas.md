# Format Paket Aplikasi NUSANTARA (.NAS)

Status: implementasi awal format kontainer versi 1.

## Tujuan

`.NAS` adalah format arsip distribusi aplikasi NUSANTARA OS. Implementasi pertama menggunakan kontainer ZIP agar dapat diperiksa dan diproses oleh pustaka internal tanpa memasang alat arsip tambahan. Ekstensi `.nas` membedakan paket aplikasi NUSANTARA dari arsip ZIP biasa.

## Struktur

Setiap paket berisi:
- `manifest.nas.json`: identitas aplikasi, versi format, target, titik masuk, izin, dan daftar berkas.
- Berkas aplikasi dan sumber daya pada jalur relatifnya.
- Hash SHA-256 untuk setiap berkas yang tercantum pada manifest; CRC-32 ZIP juga diperiksa saat ekstraksi.

Manifest versi pertama memiliki `format: "NUSANTARA-APP"` dan `versiFormat: 1`. Target yang disediakan: `pc-x86_64`, `pc-arm64`, `mobile-arm64`, `lintas-platform`, dan `sumber-nusantara`.

## Perintah berbahasa Indonesia

```sh
nusantara aplikasi kemas ./halo-indonesia
nusantara aplikasi kemas ./halo-indonesia --keluaran ./rilis/halo.nas
nusantara aplikasi buat-kunci-penerbit --ke ./kunci-penerbit
nusantara aplikasi tandatangani ./rilis/halo.nas --kunci-privat ./kunci-penerbit/nas-penerbit-privat.pem --kunci-publik ./kunci-penerbit/nas-penerbit-publik.pem --penerbit id.nusantara
nusantara aplikasi periksa-paket ./rilis/halo.nas --wajib-tanda-tangan --kunci-publik-tepercaya ./kunci-penerbit/nas-penerbit-publik.pem
nusantara aplikasi pasang ./rilis/halo.nas --ke ./aplikasi/halo --wajib-tanda-tangan --kunci-publik-tepercaya ./kunci-penerbit/nas-penerbit-publik.pem
nusantara aplikasi hapus ./aplikasi/halo --id id.halo-indonesia
```

Titik masuk default adalah `src/utama.nusantara`. Gunakan `--titik-masuk` bila struktur proyek berbeda. Perintah pemasangan meminta direktori tujuan secara eksplisit dan menolak menimpa direktori yang sudah ada.

## Keamanan dan batasan

- Jalur absolut, jalur traversal (`..`), nama jalur duplikat, tautan simbolik, dan tipe berkas khusus ditolak.
- Ekstraksi ZIP memiliki batas jumlah entri dan ukuran total untuk mengurangi risiko arsip berbahaya.
- Integritas isi diverifikasi dengan SHA-256 sebelum instalasi.
- Penghapusan hanya berjalan pada direktori yang memiliki manifest NAS yang dikenali; ID dapat diwajibkan dengan `--id`.
- Tanda tangan penerbit Ed25519 tersedia sebagai `signature.nas.json`, terpisah dari manifest. Tanda tangan mencakup isi manifest yang memuat hash setiap berkas.
- Kunci publik yang disertakan membuktikan integritas tanda tangan, tetapi belum otomatis membuktikan reputasi penerbit. Gunakan `--kunci-publik-tepercaya` untuk mencocokkan kunci dengan kunci tepercaya yang diperoleh melalui saluran terpisah.
- Kunci privat harus dijaga rahasia. Generator CLI menyimpan berkas privat dengan mode izin `0600` pada sistem yang mendukungnya.
- Izin saat runtime, sandbox, dan repositori aplikasi tepercaya masih menjadi pekerjaan lanjutan.
- Paket `.nas` saat ini adalah kontainer distribusi, bukan format executable universal. Paket sumber tidak otomatis menjadi executable native. Target PC dan Android memerlukan hasil kompilasi/runtime yang cocok dan validasi perangkat masing-masing.

## Rencana pengembangan

1. Format kontainer, manifest, SHA-256, pembuatan, pemeriksaan, pemasangan, dan penghapusan.
2. Tanda tangan digital penerbit, kebijakan izin, dan pembaruan atomik.
3. Integrasi hasil kompilasi native PC dan target Android ARM64.
4. Integrasi App Store NUSANTARA, pembaruan, rollback, dan sandbox runtime.
