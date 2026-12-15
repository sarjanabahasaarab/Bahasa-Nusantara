# Fase 407 — Attestation integritas paket native

## Tujuan
Membuat gerbang fail-closed yang membandingkan SHA-256 dan ukuran paket pada manifest dengan hasil pemeriksaan yang dinyatakan berasal dari host native.

## Kontrak
- Bukti wajib menyebut sumber `host-native` dan `berkasDipilihNative: true`.
- Hash harus berupa 64 digit heksadesimal SHA-256.
- Ukuran harus bilangan bulat aman, lebih besar dari nol, dan maksimal 4 GiB.
- Hash dibandingkan tanpa membedakan huruf besar/kecil; ukuran harus sama persis.
- Bukti yang berasal dari renderer, hash/ukuran berbeda, atau data malformed ditolak.

## Batas keamanan
Modul ini **tidak menghitung SHA-256** dan tidak membuktikan bahwa pemanggil benar-benar host native. Implementasi host C masih harus menghitung hash dari descriptor berkas yang dipilih melalui dialog native, menghindari TOCTOU, lalu mengirim hasil melalui bridge yang terautentikasi. Kontrak ini juga tidak memverifikasi tanda tangan penerbit dan tidak menjalankan pemasangan. Karena itu gerbang pemasangan tetap terkunci.
