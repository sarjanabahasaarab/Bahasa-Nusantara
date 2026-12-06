/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Adaptor runtime sumber NAS ke interpreter resmi NUSANTARA.
 * Hanya mendukung paket sumber-nusantara; bukan eksekutor biner native.
 */
import { Interpreter } from '../interpreter/interpreter';
import { PenulisOutputBuffer } from '../interpreter/outputWriter';
import { PembacaBerkasNode } from '../modul/pembacaBerkas';
import { SandboxBerkas } from '../stdlib/berkas';
import { KonteksRuntimeNAS, RuntimeHostNAS } from './nas-runtime';

export interface HasilInterpreterNAS {
  status: 'selesai';
  keluaran: string[];
  keluaranGabung: string;
  abi: 'nusantara-source-v1';
}

export interface OpsiRuntimeInterpreterNAS {
  batasWaktuEksekusiMs?: number;
  maksimalIterasiPerulangan?: number;
}

class SandboxBerkasInterpreterNAS extends SandboxBerkas {
  private readonly izin: ReadonlySet<string>;

  constructor(pembaca: PembacaBerkasNode, direktoriAplikasi: string, izin: readonly string[]) {
    super(pembaca, direktoriAplikasi);
    this.izin = new Set(izin);
  }

  private wajibIzin(nama: 'berkas-baca' | 'berkas-tulis'): void {
    if (!this.izin.has(nama)) {
      throw new Error("Aplikasi NAS tidak memiliki izin '" + nama + "'.");
    }
  }

  public override ada(jalur: string): boolean {
    this.wajibIzin('berkas-baca');
    return super.ada(jalur);
  }

  public override baca(jalur: string): string {
    this.wajibIzin('berkas-baca');
    return super.baca(jalur);
  }

  public override ukuran(jalur: string): number {
    this.wajibIzin('berkas-baca');
    return super.ukuran(jalur);
  }

  public override daftarDirektori(jalur?: string): string[] {
    this.wajibIzin('berkas-baca');
    return super.daftarDirektori(jalur);
  }

  public override apakahDirektori(jalur: string): boolean {
    this.wajibIzin('berkas-baca');
    return super.apakahDirektori(jalur);
  }

  public override tulis(jalur: string, isi: string): boolean {
    this.wajibIzin('berkas-tulis');
    return super.tulis(jalur, isi);
  }

  public override tambah(jalur: string, isi: string): boolean {
    this.wajibIzin('berkas-tulis');
    return super.tambah(jalur, isi);
  }

  public override buatDirektori(jalur: string): boolean {
    this.wajibIzin('berkas-tulis');
    return super.buatDirektori(jalur);
  }

  public override hapus(jalur: string): boolean {
    this.wajibIzin('berkas-tulis');
    return super.hapus(jalur);
  }
}

/**
 * Membuat host runtime untuk aplikasi NAS berbasis sumber NUSANTARA.
 * Validasi tanda tangan, ABI, hash payload, dan persetujuan izin tetap
 * dilakukan oleh jalankanPaketNAS sebelum adaptor ini dipanggil.
 */
export function buatRuntimeInterpreterNAS(
  opsi: OpsiRuntimeInterpreterNAS = {},
): RuntimeHostNAS<HasilInterpreterNAS> {
  const batasWaktu = Number.isFinite(opsi.batasWaktuEksekusiMs)
    ? Math.min(60_000, Math.max(100, Math.floor(opsi.batasWaktuEksekusiMs as number)))
    : 10_000;
  const maksimalIterasi = Number.isFinite(opsi.maksimalIterasiPerulangan)
    ? Math.min(1_000_000, Math.max(1, Math.floor(opsi.maksimalIterasiPerulangan as number)))
    : 100_000;

  return {
    target: 'sumber-nusantara',
    abi: 'nusantara-source-v1',
    jalankan(konteks: KonteksRuntimeNAS): HasilInterpreterNAS {
      if (konteks.manifest.target !== 'sumber-nusantara' &&
          konteks.manifest.target !== 'lintas-platform') {
        throw new Error('Interpreter sumber hanya dapat menjalankan paket NAS berbasis sumber.');
      }
      if (!konteks.titikMasuk.toLowerCase().endsWith('.nusantara')) {
        throw new Error('Titik masuk runtime sumber NAS harus berakhiran .nusantara.');
      }

      const pembaca = new PembacaBerkasNode();
      const sumber = pembaca.baca(konteks.titikMasuk);
      const keluaran = new PenulisOutputBuffer();
      const sandbox = new SandboxBerkasInterpreterNAS(
        pembaca,
        konteks.direktoriAplikasi,
        konteks.izinDisetujui,
      );
      const interpreter = new Interpreter(keluaran, {
        direktoriBasis: konteks.direktoriAplikasi,
        pembacaBerkas: pembaca,
        sandboxBerkas: sandbox,
        batasWaktuEksekusiMs: batasWaktu,
        maksimalIterasiPerulangan: maksimalIterasi,
      });

      interpreter.jalankanKode(sumber, konteks.direktoriAplikasi);
      const baris = keluaran.dapatkanSeluruhTeks();
      return {
        status: 'selesai',
        keluaran: baris,
        keluaranGabung: baris.join('\n'),
        abi: 'nusantara-source-v1',
      };
    },
  };
}
