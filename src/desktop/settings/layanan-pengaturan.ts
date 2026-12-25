/**
 * Kontrak layanan pengaturan desktop untuk penghubung ke layanan native.
 * Modul ini tidak mengaktifkan perangkat keras dengan sendirinya.
 */
export type PengaturanKunci =
  | 'wifi'
  | 'bluetooth'
  | 'volume'
  | 'mute'
  | 'mute-mikrofon'
  | 'kecerahan'
  | 'kunci-layar'
  | 'notifikasi'
  | 'skala-tampilan'
  | 'nama-pengguna';

export type NilaiPengaturan = boolean | number | string;

export type StatusLayanan<T> =
  | { berhasil: true; nilai: T; peringatanAudit?: string }
  | { berhasil: false; kode: 'TIDAK_DIDUKUNG' | 'NILAI_TIDAK_VALID' | 'LAYANAN_GAGAL'; pesan: string; peringatanAudit?: string };

export type KapabilitasPengaturan = Partial<Record<PengaturanKunci, boolean>>;

export interface PengaturanAdapter {
  bacaKapabilitas(): Promise<KapabilitasPengaturan>;
  baca(kunci: PengaturanKunci): Promise<StatusLayanan<NilaiPengaturan>>;
  terapkan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<StatusLayanan<NilaiPengaturan>>;
  berlangganan?(pendengar: (kunci: PengaturanKunci, nilai: NilaiPengaturan) => void): () => void;
}

const tipeNilai: Record<PengaturanKunci, 'boolean' | 'number' | 'string'> = {
  wifi: 'boolean',
  bluetooth: 'boolean',
  volume: 'number',
  mute: 'boolean',
  'mute-mikrofon': 'boolean',
  kecerahan: 'number',
  'kunci-layar': 'boolean',
  notifikasi: 'boolean',
  'skala-tampilan': 'string',
  'nama-pengguna': 'string',
};

function validasiNilai(kunci: PengaturanKunci, nilai: NilaiPengaturan): boolean {
  if (typeof nilai !== tipeNilai[kunci]) return false;
  if (kunci === 'volume') return Number.isFinite(nilai as number) && (nilai as number) >= 0 && (nilai as number) <= 100;
  if (kunci === 'kecerahan') return Number.isInteger(nilai) && (nilai as number) >= 0 && (nilai as number) <= 100;
  if (kunci === 'skala-tampilan') return ['90%', '100%', '110%', '125%'].includes(nilai as string);
  if (kunci === 'nama-pengguna') return (nilai as string).trim().length > 0 && (nilai as string).length <= 40;
  return true;
}

export class LayananPengaturanDesktop {
  constructor(private readonly adapter?: PengaturanAdapter) {}

  async kapabilitas(): Promise<KapabilitasPengaturan> {
    if (!this.adapter) return {};
    try {
      return await this.adapter.bacaKapabilitas();
    } catch {
      return {};
    }
  }

  async baca(kunci: PengaturanKunci): Promise<StatusLayanan<NilaiPengaturan>> {
    if (!this.adapter) {
      return { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Layanan native belum tersedia.' };
    }
    try {
      const kapabilitas = await this.adapter.bacaKapabilitas();
      if (kapabilitas[kunci] !== true) {
        return { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Fitur ini belum didukung oleh layanan sistem.' };
      }
      return await this.adapter.baca(kunci);
    } catch {
      return { berhasil: false, kode: 'LAYANAN_GAGAL', pesan: 'Layanan sistem gagal membaca pengaturan.' };
    }
  }

  async terapkan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<StatusLayanan<NilaiPengaturan>> {
    if (!validasiNilai(kunci, nilai)) {
      return { berhasil: false, kode: 'NILAI_TIDAK_VALID', pesan: 'Nilai pengaturan tidak sesuai batas yang diizinkan.' };
    }
    if (!this.adapter) {
      return { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Layanan native belum tersedia; preferensi lokal tidak mengubah perangkat.' };
    }
    try {
      const kapabilitas = await this.adapter.bacaKapabilitas();
      if (kapabilitas[kunci] !== true) {
        return { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Fitur ini belum didukung oleh layanan sistem.' };
      }
      return await this.adapter.terapkan(kunci, nilai);
    } catch {
      return { berhasil: false, kode: 'LAYANAN_GAGAL', pesan: 'Layanan sistem gagal menerapkan pengaturan.' };
    }
  }

  berlangganan(pendengar: (kunci: PengaturanKunci, nilai: NilaiPengaturan) => void): () => void {
    return this.adapter?.berlangganan?.(pendengar) ?? (() => undefined);
  }
}
