# Phase 21 — Kerangka Driver Perangkat

Kerangka driver perangkat terpadu untuk NUSANTARA OS, mengikuti rancangan `docs/os/09-arsitektur-driver-perangkat.md`.

## Kemampuan
- Registri driver dengan kategori CHAR, BLOCK, TIMER, DISPLAY, INPUT, NETWORK, USB, STORAGE, AUDIO, GPU, dan POWER.
- Registrasi perangkat dan identitas vendor/device/IRQ.
- Pemasangan driver ke perangkat dengan validasi kategori.
- Siklus hidup UNINITIALIZED → INITIALIZED → RUNNING → SUSPENDED → RUNNING, serta FAILED.
- Inisialisasi berurutan berdasarkan dependensi dan prioritas; deteksi dependensi hilang dan siklus.
- Jalur operasi perangkat, penerusan interupsi, suspend/resume, dan shutdown berurutan terbalik.
- Isolasi status FAILED, statistik, audit, dan verifikasi konsistensi relasi driver-perangkat.

## API
Lihat `src/driver-registry.js`: `daftarkanDriver`, `daftarkanPerangkat`, `pasangkanDriver`, `inisialisasiSemua`, `jalankanSemua`, `operasi`, `tanganiInterupsi`, `gantung`, `bangun`, `matikanSemua`, `verifikasi`.

## Pengujian
```sh
node --test os-mandiri/fase-21-kerangka-driver-perangkat/test/driver-registry.test.js
node os-mandiri/fase-21-kerangka-driver-perangkat/src/utama.js
```

## Batas implementasi
Fase ini menyediakan model registri dan kontrak driver perangkat lunak. Tidak ada akses port I/O, MMIO, DMA, PCI/PCIe enumeration, APIC/GIC, pengendalian IRQ nyata, atau komunikasi langsung dengan perangkat keras. Driver keyboard, display, storage, network, dan USB produksi akan dibuat pada fase lanjutan.
