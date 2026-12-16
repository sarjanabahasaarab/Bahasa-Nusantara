# Enforcement capability VFS (runtime TypeScript)

Adapter CapabilityAwareVfs mengikat operasi VFS ke ProcessManager.get_current_process_id() dari provider scheduler tepercaya. API adapter tidak menerima PID dari pemanggil.

## Kebijakan
- Baca file: filesystem.read pada file dan filesystem.traverse pada direktori induk.
- Buka untuk tulis: filesystem.write; bila file belum ada, juga wajib filesystem.create.
- Buat direktori: filesystem.create pada tujuan dan filesystem.traverse pada induk.
- Hapus: filesystem.delete pada target dan filesystem.traverse pada induk.
- Pindah: filesystem.move pada sumber dan tujuan serta izin traverse pada kedua induk.
- stat memerlukan read dan traverse induk; readdir memerlukan read dan traverse direktori.
- Path harus absolut; segmen .., backslash, dan NUL ditolak. Izin diperiksa ulang pada setiap operasi descriptor, sehingga pencabutan capability berlaku pada handle yang masih terbuka.
- Kegagalan identitas, path, atau izin selalu menolak operasi.

## Batasan keamanan
Ini enforcement runtime TypeScript, bukan batas keamanan native. Pemanggil yang dapat mengakses VirtualFileSystem langsung atau memberi PID arbitrer ke API VFS tingkat rendah dapat melewati adapter. Integrasi syscall/kernel native harus membuat PID dan tabel descriptor hanya dapat ditentukan kernel, lalu menerapkan pemeriksaan capability pada setiap syscall file. Adapter mendaftarkan hook pada ProcessManager sehingga descriptor ditutup otomatis pada process_exit maupun process_terminate. cleanupProcess(pid) tetap tersedia untuk pemulihan eksplisit dari konteks kernel PID 0.

## Pengujian
Jalankan npm run test:vfs-capabilities. Tes mencakup deny-by-default, traversal, pencabutan izin, dan pembersihan descriptor otomatis saat terminasi proses.
