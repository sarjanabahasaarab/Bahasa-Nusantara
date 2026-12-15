# Phase 10 — Sistem Penjadwalan Prosesor (CPU Scheduler)

## Fitur
- Pembuatan tugas dan ID proses simulasi.
- Status siap, berjalan, terblokir, dan selesai.
- Antrean prioritas 0–7; angka lebih tinggi mendapat prioritas lebih tinggi.
- Round-robin dalam tingkat prioritas yang sama.
- Kuantum waktu, tick, preemption, yield, blokir, bangunkan, dan penyelesaian tugas.
- Dukungan beberapa CPU logis dalam simulasi.
- Statistik, pemeriksaan konsistensi, dan integrasi logger Fase 8.
- Kontrak ukuran tumpukan dan referensi entri memori.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-10-penjadwalan-cpu/src/utama.js
node --test os-mandiri/fase-10-penjadwalan-cpu/test/penjadwal.test.js
```

## Batas implementasi
Ini masih scheduler simulasi ruang pengguna. ID tugas bukan PID kernel; tidak ada thread kernel nyata, register context save/restore, stack switch, timer interrupt hardware, affinity CPU hardware, atomic run queue, atau uji SMP fisik. Properti jumlah CPU hanya memodelkan beberapa slot eksekusi di program JavaScript.
