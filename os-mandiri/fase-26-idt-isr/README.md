# Phase 26 — Interrupt Descriptor Table (IDT) dan ISR

Modul mandiri x86_64 untuk membangun 256 gate IDT, encoding descriptor 16 byte, IDTR, kerangka ISR, metadata exception, dan dispatch handler.

## Jalankan pengujian
```sh
node --test os-mandiri/fase-26-idt-isr/test/idt-isr.test.js
node os-mandiri/fase-26-idt-isr/src/utama.js
```

## API
- `buatIDT({ alamatBasis, selectorKernel, backend })`
- `idt.setGate(vector, alamatISR, { selector, ist, jenis, dpl, present, replace })`
- `idt.registerHandler(vector, handler)`
- `idt.load()` membangun IDTR dan mengirimkannya ke `backend.lidt` bila tersedia.
- `pasangGateStandar(idt)` memasang 256 gate metadata ISR.
- `pasangHandlerExceptionStandar(idt, callbacks)` mendaftarkan handler vector 0–31.
- `buatKerangkaISR({ idt, interruptController })` menyediakan dispatch dan penghubung ke Phase 25.

## Batasan
Ini adalah model perangkat lunak. Alamat stub adalah alamat yang disediakan konfigurasi; fungsi pembangun tidak menghasilkan kode mesin ISR. Backend `lidt` hanya callback, bukan instruksi CPU native. Belum ada assembly entry/exit, penyimpanan register aktual, swapgs, TSS/IST stack fisik, IRETQ, atau pengujian pada CPU nyata. Exception yang membawa error code mengikuti metadata arsitektur x86_64.
