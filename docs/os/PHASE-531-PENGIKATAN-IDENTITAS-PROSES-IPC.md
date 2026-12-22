# Fase 531 — Pengikatan Identitas Sesi IPC ke PID dan Generasi Proses

## Tujuan
Memperketat otorisasi proses IPC agar satu sesi tepercaya tidak dapat berpindah ke PID lain hanya karena provider mengembalikan token generasi yang sama.

## Perubahan
- Otorisator mengikat ID sesi ke pasangan PID + generasi proses.
- Setiap PID diikat ke pasangan sesi + generasi proses.
- Perubahan PID pada sesi yang sudah terikat ditolak secara default.
- Perubahan generasi, konflik pemilik PID, sesi dicabut, dan konteks lintas subjek tetap ditolak.
- Pencabutan sesi membersihkan kedua indeks pengikatan.

## Pengujian
Menambahkan regresi: setelah sesi terikat pada PID 42, konteks sesi yang sama dengan PID 43 dan token generasi yang sama harus ditolak.

## Batas implementasi
Ini memperkuat model otorisasi TypeScript di host. Keabsahan PID dan generasi tetap bergantung pada provider tepercaya yang harus diimplementasikan oleh host/kernel native. Kode ini sendiri bukan penegakan kapabilitas Ring 0 dan tidak membuktikan ketersediaan kredensial peer OS native.
