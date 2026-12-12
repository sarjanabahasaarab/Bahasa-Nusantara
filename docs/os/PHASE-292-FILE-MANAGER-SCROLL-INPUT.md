# Fase 292 — Integrasi Input Scrolling Pengelola Berkas

## Implementasi
- Router desktop menerima jenis event wheel dan sentuhan mulai/gerak/akhir.
- Adapter desktop mengirim wheel ke scroll satu baris; delta positif berarti turun dan negatif berarti naik.
- Gesture sentuh mengubah posisi daftar setelah gerakan vertikal minimal 120 piksel.
- Klik track scrollbar berpindah satu halaman; klik thumb lalu gerakkan pointer menyeret thumb.
- Scroll state disimpan pada event bridge dan disinkronkan dengan jumlah item serta ukuran viewport aktif.
- Pointer selection menggunakan first_item aktif, sehingga klik pada tile setelah scrolling memilih indeks item sebenarnya.
- Renderer scrollbar menghasilkan track dan thumb saat daftar lebih panjang daripada area tampilan.

## Validasi
Workflow C11 ketat menguji pemilihan item setelah offset scroll dan perenderan scrollbar tampil/sembunyi. Sanitizer AddressSanitizer dan UndefinedBehaviorSanitizer aktif.

## Kontrak event
- WHEEL: code ditafsirkan sebagai delta bertanda; positif turun, negatif naik.
- TOUCH_START/MOVE/END: x/y adalah koordinat layar.
- POINTER_DOWN/MOVE/UP: tetap memakai event pointer desktop; drag scrollbar dikenali pada area kanan grid.

## Batasan
Driver fisik mouse/touch harus menerjemahkan hardware ke event normalisasi yang disediakan router. Renderer scrollbar perlu ditambahkan oleh compositor setelah scene grid. Storage tetap metadata RAM; belum ada disk I/O.
