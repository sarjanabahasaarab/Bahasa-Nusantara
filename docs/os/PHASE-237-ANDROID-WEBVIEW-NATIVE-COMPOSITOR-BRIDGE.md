# Fase 237 — Android WebView to Native Compositor Bridge

## Yang ditambahkan

- JavaScriptInterface NusantaraNativeCompositor pada WebView runtime lokal.
- API TypeScript PenghubungKompositorAndroidNative untuk serialisasi perintah wire ABI v1 dan pemanggilan JNI.
- Batch native dibatasi 4096 record (24 byte/record), dimensi maksimal 4096×4096, dan buffer piksel maksimal 16 MiB.
- Java mengalokasikan DirectByteBuffer, memanggil JNI secara sinkron, mengubah hasil piksel menjadi Bitmap, dan menampilkan Bitmap pada pratinjau native Android.
- JavaScript hanya memperoleh dua operasi sempit: isAvailable() dan executeWireBatch(); tidak ada akses berkas atau pemanggilan metode native arbitrer.

## Alur

TypeScript command batch -> wire ABI v1 -> Base64 -> Android WebView JavaScriptInterface -> DirectByteBuffer -> JNI -> C Host ABI -> Bitmap -> Android ImageView.

## Batasan

Runtime TypeScript Android kini mengekspos gambarNative() dan kompositorNativeTersedia(); tombol Uji Kompositor Native menjalankan batch contoh melalui JNI dan memperbarui pratinjau layar aplikasi. Pratinjau memakai Bitmap/Canvas Android, bukan framebuffer fisik perangkat. UI NUSANTARA belum sepenuhnya dirender oleh compositor native; integrasi input, jendela, dan presentasi penuh menjadi pekerjaan lanjutan.
