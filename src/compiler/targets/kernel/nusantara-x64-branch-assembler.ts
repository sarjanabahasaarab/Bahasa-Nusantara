export enum KondisiLompatanX64 {
  Sama = 0x84, TidakSama = 0x85,
  LebihKecil = 0x8c, LebihKecilSama = 0x8e,
  LebihBesar = 0x8f, LebihBesarSama = 0x8d,
  Nol = 0x84, TidakNol = 0x85,
}
interface RelokasiLokal { readonly label: string; readonly offsetDisplacement: number; readonly akhirInstruksi: number; }
export interface HasilPerakitanX64 {
  readonly bytes: Uint8Array;
  readonly label: ReadonlyMap<string, number>;
}

/** Perakit satu bagian kode dengan lompatan rel32 dan label lokal. */
export class PerakitPercabanganX64 {
  private readonly kode: number[] = [];
  private readonly label = new Map<string, number>();
  private readonly relokasi: RelokasiLokal[] = [];

  public tambah(bytes: Uint8Array): this {
    for (const byte of bytes) this.kode.push(byte);
    return this;
  }
  public tandai(nama: string): this {
    if (!nama || this.label.has(nama)) throw new Error('Label kosong atau duplikat: ' + nama);
    this.label.set(nama, this.kode.length);
    return this;
  }
  public lompat(nama: string): this {
    this.kode.push(0xe9);
    const offset = this.kode.length;
    this.kode.push(0, 0, 0, 0);
    this.relokasi.push({ label: nama, offsetDisplacement: offset, akhirInstruksi: this.kode.length });
    return this;
  }
  public lompatJika(kondisi: KondisiLompatanX64, nama: string): this {
    if (!Number.isInteger(kondisi) || kondisi < 0x80 || kondisi > 0x8f) throw new RangeError('Kode kondisi x86 tidak valid.');
    this.kode.push(0x0f, kondisi);
    const offset = this.kode.length;
    this.kode.push(0, 0, 0, 0);
    this.relokasi.push({ label: nama, offsetDisplacement: offset, akhirInstruksi: this.kode.length });
    return this;
  }
  public hasilkan(): HasilPerakitanX64 {
    const bytes = Uint8Array.from(this.kode);
    const view = new DataView(bytes.buffer);
    for (const rel of this.relokasi) {
      const tujuan = this.label.get(rel.label);
      if (tujuan === undefined) throw new Error('Label tujuan tidak ditemukan: ' + rel.label);
      const displacement = tujuan - rel.akhirInstruksi;
      if (!Number.isSafeInteger(displacement) || displacement < -0x80000000 || displacement > 0x7fffffff) {
        throw new RangeError('Relokasi rel32 di luar jangkauan untuk label: ' + rel.label);
      }
      view.setInt32(rel.offsetDisplacement, displacement, true);
    }
    return Object.freeze({ bytes, label: new Map(this.label) });
  }
}
