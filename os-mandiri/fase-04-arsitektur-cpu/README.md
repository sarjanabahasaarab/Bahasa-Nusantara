# Fase 4 — Fondasi Arsitektur CPU dan Mekanisme Eksekusi Kernel

Fase ini menetapkan kontrak data CPU yang akan dipakai fase kernel berikutnya. Cakupan awal meliputi x86_64 dan aarch64, tingkat hak akses kernel/pengguna, register, penunjuk instruksi, stack, flags/status, identitas CPU logis, serta metadata interupsi dan pengecualian.

## Isi

- `konfigurasi/arsitektur-cpu.json`: deklarasi arsitektur dan aturan.
- `src/cpu.js`: validator konfigurasi, validator konteks CPU, dan pembentuk konteks awal.
- `src/utama.js`: pemeriksaan ringkas konfigurasi.
- `test/cpu.test.js`: pengujian otomatis.

## Aturan penting

- x86_64: kernel Ring 0 dan pengguna Ring 3.
- AArch64: kernel EL1 dan pengguna EL0.
- Penunjuk stack harus selaras 16 byte.
- Saat serah-kendali, interupsi dinyatakan nonaktif.
- Konteks CPU membawa identitas CPU logis agar kelak tiap CPU memiliki keadaan terpisah.
- Register yang diwajibkan harus hadir dalam konteks.

## Menjalankan pemeriksaan

Memerlukan Node.js 20 atau lebih baru:

```sh
node os-mandiri/fase-04-arsitektur-cpu/src/utama.js
node --test os-mandiri/fase-04-arsitektur-cpu/test/cpu.test.js
```

## Batas implementasi

**Status: spesifikasi dan validator, bukan eksekusi CPU nyata.** Fase ini belum berisi assembly, penangan interupsi perangkat keras, context switch, scheduler, GDT/IDT, tabel vektor exception, atau boot kernel. Bagian tersebut akan diimplementasikan bertahap setelah kontrak ini teruji.
