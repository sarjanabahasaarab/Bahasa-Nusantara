# Fase 516 — Registry Eksekutor Layanan Sistem Native v1

## Tujuan
Menyediakan satu registry eksekusi eksplisit antara dispatcher IPC Fase 515 dan kontrak layanan sistem Fase 512. Registry tidak melakukan dynamic dispatch dan tidak bergantung pada Linux, DBus, systemd, shell, WebKit, atau API host tertentu.

## Implementasi
- Setiap pasangan layanan/metode diperiksa terhadap allowlist.
- Kapabilitas layanan diperiksa sebelum operasi; metode harus diumumkan layanan.
- Argumen divalidasi berdasarkan bentuk operasi, termasuk ID perangkat, boolean radio, konfigurasi IPv4/DNS, dan ruang lingkup audit.
- Mutasi meneruskan alasan dari konteks tepercaya dispatcher; alasan tidak diambil dari argumen renderer.
- Hasil layanan harus memiliki envelope valid dan ID permintaan yang cocok.
- Layanan yang tidak tersedia, operasi yang tidak didukung, input salah, kapabilitas gagal, dan hasil tidak valid ditolak secara fail-closed.
- Factory menghasilkan fungsi `eksekusi` yang dapat dipasang langsung ke dispatcher Fase 515.

## Batasan yang diketahui
Ini adalah registry/adapter eksekusi, bukan daemon layanan native, transport IPC, mekanisme autentikasi OS, driver, firewall, pengelola paket, atau backend kernel. Implementasi layanan nyata masih harus disediakan host native. Pemeriksaan kapabilitas dilakukan pada setiap permintaan; optimasi cache memerlukan invalidasi dan kebijakan versi sebelum ditambahkan. Pembatalan diperiksa sebelum pemanggilan; layanan wajib menghormati AbortSignal jika operasi telah dimulai.

## Pengujian
`npm run test:native-system-service-executor-registry-v1`
