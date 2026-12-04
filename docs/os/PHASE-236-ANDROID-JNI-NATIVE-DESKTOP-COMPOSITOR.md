# Fase 236 — Android JNI Native Desktop Compositor

## Cakupan

Fase ini menambahkan adapter JNI Android ARM64 untuk memanggil C Host ABI dari Fase 235.

- NativeDesktopCompositor memuat pustaka nusantara_desktop_jni secara opsional.
- API Java menerima DirectByteBuffer; buffer dipinjam secara sinkron dan tidak disimpan setelah pemanggilan JNI.
- JNI memeriksa alamat dan kapasitas direct buffer lalu meneruskan batch wire ABI v1 (24 byte per perintah) ke C Host ABI.
- CMake membangun surface, compositor bridge, wire decoder, host ABI, dan adapter JNI dalam satu shared library.
- APK dibatasi ke ABI arm64-v8a pada tahap ini.

## Penggunaan

Buat buffer piksel direct yang dapat ditulis dan buffer wire direct. Setiap record wire berukuran 24 byte, little-endian: jenis perintah, x, y, lebar, tinggi, RGBA. Panggil NativeDesktopCompositor.execute(...) dan periksa Result.isSuccess().

Format piksel memakai enum FDT yang sama dengan C Host ABI (nilai 1–4). Caller bertanggung jawab menjaga buffer tidak berubah secara bersamaan selama pemanggilan.

## Validasi

- Validasi Java: direct buffer, writable pixel buffer, dimensi, stride, format, jumlah perintah, dan ukuran wire.
- Validasi JNI: alamat/capacity direct buffer dan ukuran wire.
- Validasi C Host ABI: ukuran surface, stride, format, panjang buffer, dan batas perintah.
- Workflow membangun APK debug ARM64 dan menjalankan unit test Android.

## Batasan

Ini adalah jalur JNI Android yang nyata untuk pemanggilan C ABI, bukan integrasi TypeScript/WebView otomatis. Shell Android belum mengirim frame UI ke adapter ini. Buffer piksel adalah buffer milik caller, bukan framebuffer fisik perangkat. Tidak ada klaim compositor aktif saat boot atau menggambar seluruh tampilan Android.
