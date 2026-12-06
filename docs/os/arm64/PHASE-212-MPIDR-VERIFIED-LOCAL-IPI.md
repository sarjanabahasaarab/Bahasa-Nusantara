# Phase 212 — MPIDR-verified local IPI activation

## Perubahan

Phase ini menambahkan `nusantara_arm64_smp_ipi_enable_verified_current()`. Sebelum mengikat handler IRQ dan mengaktifkan SGI lokal, helper membaca MPIDR PE yang sedang berjalan melalui callback pembaca yang disediakan platform.

Affinity hardware (Aff3:Aff0) dibandingkan dengan affinity pada `target_mpidr` mailbox menggunakan mask MPIDR/GICv3. Jika berbeda atau pembacaan gagal, helper berhenti tanpa mengubah handler dan tanpa mengaktifkan SGI.

## Integrasi platform

Callback `read_mpidr` wajib membaca register `MPIDR_EL1` pada PE yang sama. Implementasi AArch64 minimal:

```c
static int read_current_mpidr(void *context, uint64_t *value)
{
    (void)context;
    if (value == 0) return 0;
    __asm__ volatile("mrs %0, mpidr_el1" : "=r"(*value));
    return 1;
}
```

Untuk host contract test, callback deterministik digunakan agar jalur mismatch dan kegagalan baca dapat diuji.

## Batasan

Tes host membuktikan aturan kontrak, bukan pembacaan register pada perangkat nyata. Platform masih harus menjalankan helper pada PE target, memasang vector table dan IRQ exception route, serta mengaktifkan IRQ sesuai urutan arsitektur. Belum ada bukti pengiriman SGI lintas-PE atau SMP QEMU end-to-end.
