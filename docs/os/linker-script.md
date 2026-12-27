# Linker Script Higher-Half Kernel x86_64

## 1. Tata Letak Memori
Linker script menempatkan biner pada alamat fisik 1 MiB (`0x00100000`) untuk menghindari tabrakan dengan BIOS/VGA memory di bawah 1 MiB, dan memetakan kode kernel ke virtual higher-half address space:

```ld
ENTRY(_start)

KERNEL_PHYS_BASE = 0x00100000;
KERNEL_VIRT_BASE = 0xFFFFFFFF80000000;

SECTIONS
{
    . = KERNEL_PHYS_BASE;

    .boot ALIGN(4K) :
    {
        _boot_start = .;
        *(.multiboot2)
        *(.boot_text)
        *(.boot_data)
        _boot_end = .;
    }

    . += KERNEL_VIRT_BASE;
    _kernel_start = .;

    .text ALIGN(4K) : AT(ADDR(.text) - KERNEL_VIRT_BASE)
    {
        *(.text .text.*)
    }

    .rodata ALIGN(4K) : AT(ADDR(.rodata) - KERNEL_VIRT_BASE)
    {
        *(.rodata .rodata.*)
    }

    .data ALIGN(4K) : AT(ADDR(.data) - KERNEL_VIRT_BASE)
    {
        *(.data .data.*)
    }

    .bss ALIGN(4K) : AT(ADDR(.bss) - KERNEL_VIRT_BASE)
    {
        _bss_start = .;
        *(COMMON)
        *(.bss .bss.*)
        _bss_end = .;
    }

    _kernel_end = .;
}
```

## 2. Parameter Kunci
- `AT(...)`: Menentukan alamat pemuatan fisik (Physical Load Address) yang berbeda dengan alamat tautan virtual (Virtual Link Address).
- `ALIGN(4K)`: Memastikan setiap bagian sejajar dengan batas halaman 4 KiB x86_64 untuk memudahkan penetapan hak akses halaman paging (Read-Only, Writable, NX bit).


## 3. Tata letak ruang virtual kernel

Linker image berada pada `0xFFFFFFFF80000000` (higher-half, -2 GiB). Ini berbeda dari direct map yang dimulai pada `0xFFFF800000000000`; kedua rentang tidak boleh diperlakukan sebagai satu arena.

| Base | Pemilik | Batas awal |
|---|---|---|
| `0xFFFF800000000000` | Direct physical map | 64 MiB physical saat bootstrap |
| `0xFFFF900000000000` | Kernel heap | 16 MiB target awal |
| `0xFFFFA00000000000` | PCI MMIO BAR mappings | 256 MiB reservation arena |
| `0xFFFFB00000000000` | Kernel stacks | 256 MiB stack arena |
| `0xFFFFFFFF80000000` | Kernel image | Linker-controlled image and sections |

Setiap slot PML4 berukuran 512 GiB. Penetapan slot adalah kebijakan kepemilikan ruang alamat, bukan klaim bahwa seluruh slot sudah dipetakan. Page table dibuat sesuai kebutuhan. MMIO manager harus diinisialisasi dengan base dan size eksplisit dari layout ini; jangan memakai direct map atau heap sebagai arena BAR.
