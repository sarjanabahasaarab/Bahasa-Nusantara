# Fase 493 — Penstabilan Tipe Adaptor Persisten

## Latar belakang
CI Fase 492 menemukan dua masalah tipe pada adaptor persistensi yang sudah ada:
- Pembukaan IndexedDB diinferensikan sebagai `Promise<unknown>` dan properti cache koneksi tetap dianggap mungkin `undefined`.
- Jembatan pencabutan sesi mengembalikan gabungan fungsi langsung atau Promise, sedangkan API node pemanggil mensyaratkan Promise.

## Perbaikan
- Menentukan tipe generik `Promise<IDBDatabase>` secara eksplisit ketika membuka basis data.
- Mengembalikan cache koneksi yang baru saja dibuat dengan penegasan setelah inisialisasi.
- Menjadikan `mulai()` pada jembatan pencabutan sesi sebagai fungsi async yang menormalkan hasil langganan menjadi Promise.

## Validasi
Perubahan ditujukan untuk menghilangkan galat tipe yang tercatat pada dua berkas tersebut. Pemeriksaan penuh TypeScript masih dapat menemukan masalah lain yang tidak termasuk cakupan fase ini; status akhir mengikuti CI PR.
