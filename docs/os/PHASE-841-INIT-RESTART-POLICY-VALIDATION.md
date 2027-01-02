# Fase 841 — Validasi batas bawah kebijakan restart layanan

## Temuan
Validasi spesifikasi layanan sebelumnya hanya menolak nilai kebijakan restart yang lebih besar daripada `NUS_INIT_RESTART_ALWAYS`. Karena enum kebijakan restart dapat direpresentasikan sebagai nilai bertanda, nilai negatif hasil cast dapat lolos pemeriksaan tersebut lalu disimpan sebagai kebijakan layanan.

## Perbaikan
Validasi kini menolak nilai di bawah `NUS_INIT_RESTART_NEVER` maupun di atas `NUS_INIT_RESTART_ALWAYS` sebelum slot layanan diubah.

## Regresi
Tes supervisor layanan mengirim `(nus_init_restart_policy_t)-1` dan memastikan:
- registrasi mengembalikan `NUS_INIT_INVALID_ARGUMENT`;
- jumlah layanan tidak berubah;
- output ID layanan tetap pada nilai sentinel.

## Batasan
Perubahan ini memvalidasi spesifikasi kebijakan restart saat registrasi. Ini tidak mengubah algoritme restart, scheduler, atau integrasi peluncuran proses.
