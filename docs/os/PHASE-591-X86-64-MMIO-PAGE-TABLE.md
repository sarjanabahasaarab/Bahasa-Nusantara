# Phase 591 — Pemetaan MMIO pada page table x86_64

## Implementasi
- Menambahkan walker PML4 → PDPT → PD → PT untuk halaman 4 KiB.
- Alamat virtual harus canonical 48-bit dan alamat fisik harus sejajar halaman serta berada dalam lebar alamat yang dinyatakan.
- Pemetaan MMIO selalu Supervisor-only, writable, NX, dan memakai PWT+PCD sebagai kebijakan konservatif uncached.
- Tabel antara yang belum ada dialokasikan melalui backend; kegagalan di tengah proses menghapus entri yang baru dipasang dan melepas frame tabel baru.
- Entri tabel induk yang sudah ada wajib writable; pemetaan/unmap ditolak jika ada tingkat PML4/PDPT/PD yang read-only. Izin entri yang sudah ada tidak diubah diam-diam.
- Unmap mensyaratkan alamat fisik yang diharapkan cocok dan atribut MMIO masih sesuai, lalu menjalankan invalidasi TLB.
- Tabel antara kosong sengaja tidak dibebaskan untuk menghindari pelepasan tabel yang mungkin masih direferensikan pemetaan lain.

## Kontrak backend
Backend wajib menyediakan akses pointer kernel yang valid ke frame page-table, allocator frame tabel yang menghasilkan halaman kosong 4 KiB, pelepas frame, serta callback invalidasi yang menyelesaikan INVLPG dan TLB shootdown lintas CPU sebelum kembali. Pemanggil harus menserialisasi perubahan page table, mengelola lifetime root PML4, dan memastikan page-table frame tidak alias sebagai memori biasa.

## Batas keselamatan
Modul ini belum terhubung ke PMM/VMM boot kernel dan belum menyediakan pemetaan VA bebas, deteksi konflik rentang VA, cache-type coordination dengan MTRR/PAT, atau lock lintas CPU. PWT+PCD adalah kebijakan PTE, bukan bukti bahwa seluruh platform mengimplementasikan UC persis sama tanpa koordinasi PAT/MTRR. Jangan aktifkan PCI Memory Space atau Bus Master hanya berdasarkan tes ini.

## Pengujian
Workflow menjalankan strict C11 host tests untuk map/unmap, mapping duplikat, ketidakcocokan alamat fisik, canonical/alignment checks, dan rollback alokasi tabel. Tes memakai page-table backend tiruan; bukan QEMU dan bukan perangkat fisik.
