/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Adaptor runtime sumber NAS ke interpreter resmi NUSANTARA.
 * Hanya mendukung paket sumber-nusantara; bukan eksekutor biner native.
 */
import { ArchiveBuilder } from '../build/archive-builder';
import { Interpreter } from '../interpreter/interpreter';
import { PenulisOutputBuffer } from '../interpreter/outputWriter';
import { PembacaBerkas, PembacaBerkasMemori, PembacaBerkasNode } from '../modul/pembacaBerkas';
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

/**
 * Snapshot payload terverifikasi ke memori sebelum interpreter dijalankan.
 * Berkas teks tersedia untuk modul dan API berkas; aset biner tetap berada
 * di paket, tetapi belum diekspos oleh API berkas teks interpreter.
 */
function buatPembacaSnapshotNAS(konteks: KonteksRuntimeNAS): PembacaBerkasMemori {
  const pembacaNode = new PembacaBerkasNode();
  const berkasTeks: Record<string, string> = Object.create(null);
  const decoder = new TextDecoder('utf-8', { fatal: true });

  for (const entri of konteks.manifest.berkas) {
    const jalur = pembacaNode.gabungJalur(konteks.direktoriAplikasi, entri.jalur);
    const bytes = pembacaNode.bacaBiner(jalur);
    const hashAktual = ArchiveBuilder.computeSha256(bytes);
    if (bytes.byteLength !== entri.ukuran || hashAktual !== entri.sha256) {
      throw new Error('Integritas berkas NAS berubah saat membuat snapshot: ' + entri.jalur);
    }

    try {
      berkasTeks[jalur] = decoder.decode(bytes);
    } catch {
      if (entri.jalur.toLowerCase().endsWith('.nusantara')) {
        throw new Error('Berkas sumber NUSANTARA bukan teks UTF-8 yang valid: ' + entri.jalur);
      }
      // Aset biner belum diekspos oleh API berkas teks runtime sumber.
    }
  }

  return new PembacaBerkasMemori(berkasTeks, konteks.direktoriAplikasi);
}


/**
 * Pembaca khusus pemuat modul. Metadata, pencarian, dan isi modul tidak boleh
 * melewati persetujuan berkas-baca hanya karena sumber utama sudah dimuat host.
 */
class PembacaBerkasTerbatasNAS implements PembacaBerkas {
  constructor(
    private readonly dasar: PembacaBerkasMemori,
    private readonly izin: ReadonlySet<string>,
  ) {}

  private wajibBaca(): void {
    if (!this.izin.has('berkas-baca')) {
      throw new Error("Pemuat modul NAS ditolak: aplikasi tidak memiliki izin 'berkas-baca'.");
    }
  }
  private wajibTulis(): void {
    if (!this.izin.has('berkas-tulis')) {
      throw new Error("Pemuat modul NAS ditolak: aplikasi tidak memiliki izin 'berkas-tulis'.");
    }
  }

  apakahAda(jalur: string): boolean { this.wajibBaca(); return this.dasar.apakahAda(jalur); }
  baca(jalur: string): string { this.wajibBaca(); return this.dasar.baca(jalur); }
  bacaBiner(jalur: string): Uint8Array { this.wajibBaca(); return this.dasar.bacaBiner(jalur); }
  daftarDirektori(jalur: string): string[] { this.wajibBaca(); return this.dasar.daftarDirektori(jalur); }
  apakahDirektori(jalur: string): boolean { this.wajibBaca(); return this.dasar.apakahDirektori(jalur); }
  tulis(jalur: string, konten: string): void { this.wajibTulis(); this.dasar.tulis(jalur, konten); }
  tulisBerkas(jalur: string, konten: string): void { this.wajibTulis(); this.dasar.tulisBerkas(jalur, konten); }
  buatDirektori(jalur: string): void { this.wajibTulis(); this.dasar.buatDirektori(jalur); }
  jalurAbsolut(jalur: string): string { return this.dasar.jalurAbsolut(jalur); }
  direktoriDari(jalur: string): string { return this.dasar.direktoriDari(jalur); }
  gabungJalur(...bagian: string[]): string { return this.dasar.gabungJalur(...bagian); }
  normalisasiJalur(jalur: string): string { return this.dasar.normalisasiJalur(jalur); }
}

class SandboxBerkasInterpreterNAS extends SandboxBerkas {
  private readonly izin: ReadonlySet<string>;

  constructor(pembaca: PembacaBerkasMemori, direktoriAplikasi: string, izin: readonly string[]) {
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

      const pembaca = buatPembacaSnapshotNAS(konteks);
      const sumber = pembaca.baca(konteks.titikMasuk);
      const keluaran = new PenulisOutputBuffer();
      const pembacaModul = new PembacaBerkasTerbatasNAS(pembaca, new Set(konteks.izinDisetujui));
      const sandbox = new SandboxBerkasInterpreterNAS(
        pembaca,
        konteks.direktoriAplikasi,
        konteks.izinDisetujui,
      );
      const interpreter = new Interpreter(keluaran, {
        direktoriBasis: konteks.direktoriAplikasi,
        pembacaBerkas: pembacaModul,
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
