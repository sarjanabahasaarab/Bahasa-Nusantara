# Fase 358 — Integrasi Native Siklus Kunci Arsip NAS

## Yang ditambahkan
- Adapter host untuk meneruskan lifecycle kunci ke binding native Linux, Windows, dan macOS.
- Pemeriksaan platform agar binding tidak dapat dipakai pada sistem operasi yang salah.
- Penyimpanan kunci baru wajib create-only; benturan ID harus ditolak.
- Pointer kunci aktif wajib diperbarui atomik setelah keberadaan dan ukuran kunci diverifikasi.
- Semua hasil kunci dari binding disalin seperlunya dan buffer asal dibersihkan.
- Host dapat mempertahankan beberapa kunci lama dan mengaktifkan kembali ID lama untuk arsip sebelumnya.

## Kontrak executable host
Binding native harus menggunakan Linux Secret Service/libsecret, Windows Credential Manager, atau macOS Security.framework Keychain. Implementasi wajib menghindari argumen proses/log yang memuat rahasia, menolak overwrite kunci, serta menyediakan perubahan pointer aktif atomik. Kontrak TypeScript ini adalah titik integrasi; bukan klaim bahwa binding Win32/Security.framework atau provisioning Secret Service sudah tersedia pada semua executable.

## Batasan
- Pengujian fase ini memakai binding tiruan lintas platform.
- Host executable harus menginjeksi implementasi native yang benar dan menguji pada OS nyata sebelum fitur dinyatakan aktif.
- Tidak ada fallback plaintext, file, environment variable, atau renderer.
- Penghapusan kunci historis tidak disediakan; kunci lama dipertahankan untuk dekripsi arsip.
