# Fase 6 — Sistem Interupsi dan Pengecualian CPU

Fase ini membangun kontrak arsitektur dan validator untuk kejadian CPU pada x86_64 dan AArch64. Implementasi diselaraskan dengan Fase 2 (tingkat privilege), Fase 3 (interupsi nonaktif pada serah-terima boot), Fase 4 (konteks CPU), dan Fase 5 (kesalahan halaman).

## Isi
- `konfigurasi/interupsi.json`: kebijakan arsitektur, rentang vektor, dan batas nesting.
- `src/interupsi.js`: validator metadata gerbang IDT x86, validator kelas/tingkat exception AArch64, pengurutan prioritas, pengendali status aktif, nesting, dan kebijakan EOI.
- `src/utama.js`: contoh validasi kedua arsitektur dan simulasi dispatch.
- `test/interupsi.test.js`: 40 pengujian otomatis.
- `.github/workflows/nusantara-os-phase6.yml`: CI khusus Fase 6.

## Menjalankan
Memerlukan Node.js 20 atau lebih baru.

    node os-mandiri/fase-06-interupsi-pengecualian/src/utama.js
    node --test os-mandiri/fase-06-interupsi-pengecualian/test/interupsi.test.js

## Batas implementasi
Status fase ini adalah kontrak, validator, dan simulasi ruang pengguna. Metadata IDT bukan tabel IDT yang dimuat CPU; belum ada stub ISR assembly, instruksi `lidt`, pengaturan vector table AArch64, exception entry/return assembly, APIC/GIC, pengiriman EOI ke perangkat keras, atau uji boot fisik/VM. Pekerjaan perangkat keras tersebut harus ditambahkan dan diuji pada fase kernel/driver berikutnya.
