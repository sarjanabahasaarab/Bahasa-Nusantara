# Phase 666 — x86_64 PMM IRQ-safe guard adapter

## Tujuan

Phase 665 menyediakan kontrak sinkronisasi generik bagi physical memory
manager (PMM). Fase ini menyediakan adapter x86_64 yang menghubungkan kontrak
tersebut ke primitive spinlock IRQ-save/restore yang sudah tersedia.

## Implementasi

- Adapter berada di `src/runtime/os/arch/x86_64/x86-pmm-guard.[ch]`.
- Adapter memiliki spinlock khusus PMM. Lock tidak berbagi kepemilikan dengan
  page-table lock, sehingga tidak memperkenalkan urutan penguncian silang
  antara operasi PMM dan page-table.
- Akuisisi lock mematikan interrupt lokal sebelum spin, lalu menyimpan status
  interrupt sebelumnya pada token per pemanggilan.
- Pelepasan meneruskan token yang sama sehingga status interrupt sebelumnya
  dipulihkan, bukan selalu diaktifkan tanpa syarat.
- Kegagalan pelepasan lock dianggap kerusakan invariant fatal dan memicu trap.

## Urutan integrasi yang diwajibkan

1. Zero-inisialisasi objek guard yang masa hidupnya setidaknya sepanjang PMM.
2. Inisialisasi PMM dan seluruh metadata bootstrap pada BSP.
3. Inisialisasi adapter dengan callback IRQ-save/restore arsitektur yang nyata.
4. Pastikan `nus_x86_64_pmm_guard_init()` berhasil sebelum CPU sekunder
   dilepas atau sebelum akses PMM lintas-CPU diizinkan.
5. Baru setelah itu, aktifkan jalur yang dapat memanggil PMM dari beberapa CPU.

Callback IRQ wajib mempertahankan status sebelumnya secara tepat. Callback
simulasi pthread pada pengujian hanya memvalidasi kontrak token dan kontensi
software; ia bukan pengganti pengujian interrupt hardware.

## Batas keselamatan

Fase ini menyediakan adapter dan pengujian host. Ia **tidak** mengklaim bahwa
jalur boot PC saat ini sudah memasang adapter, bahwa AP telah aktif, atau bahwa
SMP PMM telah terbukti pada QEMU/hardware. Wiring ke bootstrap produksi harus
dilakukan pada titik yang memiliki callback IRQ nyata dan sebelum startup AP.
Jangan mengaktifkan akses PMM lintas-CPU hanya berdasarkan keberhasilan tes host.

## Validasi

Workflow Phase 666 menjalankan kompilasi C11 ketat untuk PMM, spinlock, dan
adapter, lalu menguji beberapa thread yang berulang kali mengalokasikan dan
membebaskan frame. Tes memverifikasi jumlah frame kembali ke nilai awal,
lock tidak tertinggal dalam keadaan held, serta status interrupt lokal pulih
setelah setiap operasi.
