# Audit Batas Implementasi ABI Kernel–Userland Phase 51

Tanggal audit: 2026-12-06  
Cabang acuan: `main` pada saat audit  
Status: **KONTRAK TERSEDIA — JALUR x86-64 BARE-METAL BELUM TERVERIFIKASI**

## Ringkasan

Phase 51 menyediakan kontrak ABI userland x86-64 di lapisan TypeScript. Kontrak tersebut berguna untuk membakukan nomor syscall, urutan register, versi, fitur, dan nilai balik. Namun kontrak TypeScript tidak dengan sendirinya memasang handler CPU, mengatur MSR, menyimpan register pada entry, atau melakukan `SYSRETQ/IRETQ`.

Karena itu, Phase 51 tidak boleh dipromosikan menjadi "syscall x86-64 nyata" hanya berdasarkan kelulusan `uji_abi_ruang_pengguna_fase51.ts`.

## Bukti yang ditemukan

1. `src/runtime/os/abi/userland-abi.ts` menyatakan secara eksplisit bahwa modul ini mendeskripsikan ABI dan tidak menjalankan instruksi CPU istimewa.
2. `UserlandABI.decodeSyscallFrame()` membaca register dari objek `RegisterContext`; ini pengujian/konversi data, bukan pembacaan register CPU.
3. `src/runtime/os/syscall/syscall-dispatcher.ts` menyediakan `dispatchFromRegisters()` asinkron TypeScript beserta validasi pointer/copyin/copyout melalui accessor yang diinjeksi.
4. Pohon sumber `src/runtime/os/arch` pada audit ini memuat implementasi bare-metal AArch64, termasuk `user-entry.S`, `user-syscall.c`, `user-syscall.h`, exception routing, dan pengujian EL0. Tidak ditemukan direktori `x86_64` di bawah jalur tersebut.
5. Jalur AArch64 menggunakan exception `SVC`/EL1 dan frame exception AArch64. Itu bukti untuk target ARM64, bukan bukti bahwa instruksi `SYSCALL/SYSRETQ` x86-64 telah diimplementasikan.

## Batas klaim

| Area | Status audit |
|---|---|
| Manifest ABI x86-64 versi 1.0.0 | Tersedia di TypeScript |
| Dekode frame register dan hasil signed 64-bit | Tersedia sebagai helper TypeScript |
| Dispatcher syscall simulasi/host | Tersedia di TypeScript |
| Jalur CPU x86-64 `SYSCALL` entry | Belum ditemukan / belum dibuktikan |
| Konfigurasi `STAR/LSTAR/FMASK` dan EFER.SCE | Belum ditemukan / belum dibuktikan |
| Stack kernel per-thread/per-CPU dan preservasi konteks x86-64 | Belum ditemukan / belum dibuktikan |
| Return aman melalui `SYSRETQ` atau fallback `IRETQ` | Belum ditemukan / belum dibuktikan |
| QEMU x86-64 yang menjalankan syscall dari ring 3 | Belum ada bukti pada audit ini |
| Jalur syscall EL0 AArch64 | Ada implementasi dan suite uji tersendiri |

"Belum ditemukan" berarti tidak ada bukti pada jalur sumber yang diaudit; bukan klaim bahwa fitur mustahil dibuat.

## Gerbang penyelesaian Phase 51/52

Phase 51/52 baru boleh dinyatakan selesai untuk x86-64 setelah seluruh hal berikut tersedia:

- Entry assembly yang menyimpan seluruh register yang diwajibkan ABI dan membangun frame yang tervalidasi.
- Inisialisasi EFER.SCE serta MSR STAR/LSTAR/FMASK dengan selector dan alamat entry yang benar.
- Stack kernel yang dipilih dari data thread/per-CPU tepercaya, bukan dari pointer userland.
- Validasi alamat instruksi kembali dan stack pengguna; jalur return aman menangani kondisi yang tidak dapat direpresentasikan oleh SYSRETQ.
- Dispatcher C/kernel yang sinkron dan terhubung ke tabel syscall produksi, bukan memanggil Promise/Date API TypeScript.
- Copyin/copyout menggunakan page table address-space pemanggil dan menangani page fault tanpa membocorkan privilege.
- Uji QEMU: masuk ring 3, syscall valid, nomor tidak dikenal, pointer tidak sah, register preservation, dan kembali ke ring 3.
- Artefak ELF, log serial, konfigurasi QEMU/toolchain, sentinel, dan checksum disimpan sebagai bukti.

## Urutan kerja yang disarankan

1. Jangan menambah syscall aplikasi sebelum jalur CPU entry/return x86-64 tersedia.
2. Buat modul arsitektur `src/runtime/os/arch/x86_64` dengan kontrak frame dan assembly entry minimal.
3. Tambahkan bootstrap MSR dan stack per-CPU/thread dengan pemeriksaan preflight.
4. Hubungkan entry ke dispatcher kernel sinkron dan validasi address-space.
5. Bangun fixture QEMU khusus ring 3; jalankan kasus positif dan negatif.
6. Setelah bukti QEMU lulus, baru stabilkan manifest ABI untuk konsumsi SDK/.NAS.

## Catatan kualitas

Dokumen ini adalah audit batas implementasi, bukan sertifikasi kernel. Status implementasi harus diperbarui hanya setelah kode, pengujian, log, dan artefak target tersedia. Jangan mengganti uji yang gagal dengan simulasi yang lebih longgar atau menganggap kelulusan TypeScript sebagai bukti eksekusi CPU.
