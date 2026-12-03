# Phase 213 — IRQ exception/runtime bridge

## Perubahan

Menambahkan adapter `nusantara_arm64_irq_runtime_exception_dispatch()` agar router exception per-CPU dapat meneruskan vector IRQ AArch64 (current-EL SPx IRQ vector 5 dan lower-EL AArch64 IRQ vector 9) ke `nusantara_arm64_irq_runtime_handle_one()`.

Adapter hanya mengembalikan frame yang sama setelah runtime menyelesaikan interrupt. Pemilihan frame task/context switch tetap menjadi tanggung jawab hook exception-return yang terpisah. Token spurious tetap tidak di-EOI sesuai perilaku GIC runtime.

## Integrasi

Saat menyiapkan router per-CPU, gunakan alamat objek IRQ runtime sebagai `irq_context`. Pastikan `percpu.irq_scheduler` menunjuk objek yang sama karena router memvalidasi relasi tersebut sebelum dispatch.

## Batasan

Ini menyambungkan jalur C-level router ke IRQ runtime, tetapi tidak memasang vector table, mengatur VBAR_EL1, mengaktifkan DAIF, atau mengirim SGI. Pengujian host memeriksa adapter dan EOI melalui mock CPU interface; bukan bukti penerimaan interrupt pada QEMU/perangkat ARM64.
