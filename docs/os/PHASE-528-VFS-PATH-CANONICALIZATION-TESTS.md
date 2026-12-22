# Fase 528 — Uji adversarial kanonisasi jalur VFS

## Tujuan
Memperkuat regresi keamanan untuk batas jalur pada `CapabilityAwareVfs`. Fase ini menambahkan pengujian pada jalur input yang berpotensi menimbulkan traversal, bypass normalisasi, atau perbedaan interpretasi byte.

## Cakupan pengujian
- Menolak jalur relatif dan segmen `..`.
- Menolak pemisah direktori gaya Windows.
- Menolak karakter kontrol ASCII, DEL, dan NUL.
- Menegakkan batas total jalur 4096 byte dan batas segmen 255 byte.
- Mengukur batas segmen berdasarkan byte UTF-8, bukan jumlah karakter.
- Memastikan segmen `.` dinormalisasi secara konsisten.
- Memastikan input yang ditolak tidak meninggalkan descriptor terbuka.

## Validasi
Pengujian ditambahkan ke `pengujian/os/uji_file_descriptor_generation_v1.ts`, yang sudah terdaftar pada rangkaian pengujian utama melalui skrip `test:file-descriptor-generation-v1`.

## Batas klaim
Ini adalah pengujian adapter VFS TypeScript. Ini bukan bukti bahwa seluruh jalur filesystem native Ring 0, driver penyimpanan, atau hardware telah menerapkan kebijakan yang sama. Integrasi dan pengujian kernel native tetap menjadi pekerjaan terpisah.
