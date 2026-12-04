# ARM64 Phase 195 — Identitas Proses Aktif

## Tujuan

Menyediakan accessor PID native yang mengambil identitas dari task yang benar-benar berstatus RUNNING pada scheduler ARM64 milik CPU pemiliknya. PID tidak boleh berasal dari register argumen syscall atau input aplikasi.

## Perubahan

- `nusantara_arm64_process_bootstrap_t` menyimpan `process_id` yang diberikan jalur bootstrap kernel dan mengosongkannya saat rollback maupun destroy.
- `nusantara_arm64_process_scheduler_attach` menolak PID nol dan PID yang sudah terpasang pada task lain dalam scheduler yang sama.
- `nusantara_arm64_process_scheduler_current_process_id` memvalidasi scheduler aktif, kepemilikan CPU, indeks current, status RUNNING, binding proses, status lifecycle, dan PID nonzero sebelum mengisi output.
- Jika pemeriksaan gagal, output PID tidak diubah.
- Uji host memverifikasi PID aktif, duplikasi PID, task bukan RUNNING, proses exited, dan pemanggilan dari CPU non-owner.

## Kontrak keamanan

Accessor ini hanya sah dipanggil pada jalur kernel di CPU pemilik scheduler. Pemanggil tidak boleh memasok PID sendiri. Kernel harus meneruskan hasil accessor ke service syscall atau pemeriksa kapabilitas yang dipercaya.

## Batas verifikasi

Uji host memvalidasi kontrak data dan guard kepemilikan CPU; ini bukan bukti bahwa context switch hardware atau ERET telah terjadi pada perangkat. Integrasi ke dispatcher syscall ARM64 dan enforcement izin pada operasi filesystem masih merupakan tahap berikutnya. Jangan mengklaim isolasi filesystem native selesai hanya berdasarkan accessor ini.
