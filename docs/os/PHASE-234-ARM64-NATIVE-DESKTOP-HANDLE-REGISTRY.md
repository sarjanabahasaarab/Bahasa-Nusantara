# Phase 234 — ARM64 Native Desktop Surface Handle Registry

## Tujuan

Menyediakan titik masuk C yang stabil untuk menghubungkan transport wire TypeScript/host dengan surface framebuffer native tanpa mengekspos pointer surface ke pemanggil FFI.

## Implementasi

- ABI versi 1 dengan handle opaque 32-bit nonzero.
- Registry statis terbatas 32 surface; tidak memakai allocator atau dependensi OS.
- Registrasi, eksekusi batch wire 24-byte melalui handle, dan pelepasan handle.
- Handle baru tidak langsung dipakai ulang; pencarian handle memeriksa entri aktif.
- Validasi handle nol, handle tidak dikenal, kapasitas penuh, dan propagasi kegagalan eksekusi.

## Kontrak lifecycle dan konkurensi

Pemilik surface tetap bertanggung jawab atas alokasi, mapping, dan masa hidup objek surface. Surface tidak boleh dihancurkan atau di-unmap sebelum unregister berhasil. Semua operasi registry wajib diserialisasi oleh host; implementasi ini sengaja tidak mengasumsikan mutex kernel atau runtime tertentu.

## Validasi

Tes C menggunakan framebuffer buffer sintetis, memverifikasi registrasi, eksekusi melalui handle, penolakan handle tidak dikenal, panjang wire tidak cocok, unregister, dan penggunaan ulang slot.

## Batas yang belum diselesaikan

Ini adalah registry/entrypoint native C yang dapat dipanggil host. Belum ada addon Node-API, JNI Android, pemuatan shared library, atau pemanggilan FFI langsung dari TypeScript. Belum membuktikan integrasi dengan boot compositor, MMU, QEMU, atau perangkat fisik.
