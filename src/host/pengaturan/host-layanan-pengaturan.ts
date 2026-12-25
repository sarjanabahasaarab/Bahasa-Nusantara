/**
 * Fase 335 — inti layanan host native Pengaturan.
 * Modul ini tidak memuat driver perangkat keras; backend harus disediakan host tepercaya.
 */
import type {
  KapabilitasPengaturan,
  NilaiPengaturan,
  PengaturanKunci,
  StatusLayanan,
} from '../../desktop/settings/layanan-pengaturan';
import type { JembatanPengaturanNative } from '../../desktop/settings/adapter-pengaturan-native';
import { buatPencatatPeristiwaKeamanan, type PenyimpanPeristiwaKeamanan } from '../keamanan/pencatat-peristiwa-keamanan';

export type AksiPengaturan = 'baca' | 'terapkan';

export interface BackendPengaturanNative {
  kapabilitas(): Promise<KapabilitasPengaturan>;
  baca(kunci: PengaturanKunci): Promise<StatusLayanan<NilaiPengaturan>>;
  terapkan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<StatusLayanan<NilaiPengaturan>>;
  berlangganan?(pendengar: (kunci: PengaturanKunci, nilai: NilaiPengaturan) => void): () => void;
}

export type PemeriksaIzinPengaturan = (
  kunci: PengaturanKunci,
  aksi: AksiPengaturan,
) => boolean | Promise<boolean>;

const kunciDikenal: PengaturanKunci[] = [
  'wifi', 'bluetooth', 'volume', 'mute', 'mute-mikrofon', 'kecerahan', 'kunci-layar', 'notifikasi',
  'skala-tampilan', 'nama-pengguna',
];

function nilaiValid(kunci: PengaturanKunci, nilai: unknown): nilai is NilaiPengaturan {
  if (['wifi', 'bluetooth', 'kunci-layar', 'notifikasi'].includes(kunci)) return typeof nilai === 'boolean';
  if (kunci === 'mute' || kunci === 'mute-mikrofon') return typeof nilai === 'boolean';
  if (kunci === 'volume') return typeof nilai === 'number' && Number.isFinite(nilai) && nilai >= 0 && nilai <= 100;
  if (kunci === 'kecerahan') return typeof nilai === 'number' && Number.isInteger(nilai) && nilai >= 0 && nilai <= 100;
  if (kunci === 'skala-tampilan') return typeof nilai === 'string' && ['90%', '100%', '110%', '125%'].includes(nilai);
  return kunci === 'nama-pengguna' && typeof nilai === 'string' && nilai.trim().length > 0 && nilai.length <= 40;
}

const tidakDidukung = (): StatusLayanan<NilaiPengaturan> => ({
  berhasil: false,
  kode: 'TIDAK_DIDUKUNG',
  pesan: 'Backend native untuk pengaturan ini belum dipasang.',
});

const gagal = (): StatusLayanan<NilaiPengaturan> => ({
  berhasil: false,
  kode: 'LAYANAN_GAGAL',
  pesan: 'Layanan host gagal memproses permintaan.',
});

export class HostLayananPengaturan implements JembatanPengaturanNative {
  private pendengar = new Set<(perubahan: unknown) => void>();
  private berhentiBackend?: () => void;
  private readonly pencatatKeamanan?: ReturnType<typeof buatPencatatPeristiwaKeamanan>;

  constructor(
    private readonly backend?: BackendPengaturanNative,
    private readonly izinkan: PemeriksaIzinPengaturan = () => false,
    penyimpanPeristiwaKeamanan?: PenyimpanPeristiwaKeamanan,
  ) {
    this.pencatatKeamanan = penyimpanPeristiwaKeamanan
      ? buatPencatatPeristiwaKeamanan(penyimpanPeristiwaKeamanan)
      : undefined;
    if (backend?.berlangganan) {
      this.berhentiBackend = backend.berlangganan((kunci, nilai) => {
        if (!kunciDikenal.includes(kunci) || !nilaiValid(kunci, nilai)) return;
        void this.teruskanPerubahan(kunci, nilai);
      });
    }
  }

  private async teruskanPerubahan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<void> {
    try {
      if (!await this.izinkan(kunci, 'baca')) return;
      for (const pendengar of this.pendengar) pendengar({ kunci, nilai });
    } catch { /* Perubahan tidak diteruskan jika pemeriksaan izin gagal. */ }
  }

  private async catatPeristiwaPengaturan(
    kunci: PengaturanKunci,
    hasil: 'berhasil' | 'gagal' | 'ditolak',
  ): Promise<boolean> {
    if (!this.pencatatKeamanan) return true;
    const aksi: Record<PengaturanKunci, string> = {
      wifi: 'ubah_wifi', bluetooth: 'ubah_bluetooth', volume: 'ubah_volume', mute: 'ubah_mute_audio', 'mute-mikrofon': 'ubah_mute_mikrofon', kecerahan: 'ubah_kecerahan',
      'kunci-layar': 'ubah_kunci_layar', notifikasi: 'ubah_notifikasi',
      'skala-tampilan': 'ubah_skala_tampilan', 'nama-pengguna': 'ubah_nama_pengguna',
    };
    try {
      await this.pencatatKeamanan.catat({
        domain: 'layanan_sistem', sumber: 'pengaturan_host', aksi: aksi[kunci], hasil,
        waktu: new Date().toISOString(),
        ringkasan: `Operasi pengaturan ${kunci} ${hasil === 'berhasil' ? 'berhasil' : hasil === 'ditolak' ? 'ditolak' : 'gagal'}.`,
      });
      return true;
    } catch { return false; }
  }

  async bacaKapabilitas(): Promise<KapabilitasPengaturan> {
    if (!this.backend) return {};
    try {
      const sumber = await this.backend.kapabilitas();
      const hasil: KapabilitasPengaturan = {};
      for (const kunci of kunciDikenal) {
        if (sumber[kunci] === true) hasil[kunci] = true;
      }
      return hasil;
    } catch {
      return {};
    }
  }

  async baca(kunci: PengaturanKunci): Promise<StatusLayanan<NilaiPengaturan>> {
    if (!kunciDikenal.includes(kunci)) return tidakDidukung();
    try {
      if (!await this.izinkan(kunci, 'baca')) {
        return { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Izin membaca pengaturan tidak diberikan.' };
      }
      if (!this.backend || (await this.bacaKapabilitas())[kunci] !== true) return tidakDidukung();
      const hasil = await this.backend.baca(kunci);
      if (hasil.berhasil && !nilaiValid(kunci, hasil.nilai)) return gagal();
      return hasil;
    } catch {
      return gagal();
    }
  }

  async terapkan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<StatusLayanan<NilaiPengaturan>> {
    if (!kunciDikenal.includes(kunci) || !nilaiValid(kunci, nilai)) {
      return { berhasil: false, kode: 'NILAI_TIDAK_VALID', pesan: 'Kunci atau nilai pengaturan tidak valid.' };
    }
    try {
      if (!await this.izinkan(kunci, 'terapkan')) {
        const tercatat = await this.catatPeristiwaPengaturan(kunci, 'ditolak');
        return { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Izin mengubah pengaturan tidak diberikan.', ...(tercatat ? {} : { peringatanAudit: 'Penolakan tidak berhasil disimpan ke jurnal keamanan.' }) };
      }
      if (!this.backend || (await this.bacaKapabilitas())[kunci] !== true) return tidakDidukung();
      const hasil = await this.backend.terapkan(kunci, nilai);
      if (hasil.berhasil && !nilaiValid(kunci, hasil.nilai)) return gagal();
      if (!hasil.berhasil && (hasil.kode === 'TIDAK_DIDUKUNG' || hasil.kode === 'NILAI_TIDAK_VALID')) return hasil;
      const tercatat = await this.catatPeristiwaPengaturan(kunci, hasil.berhasil ? 'berhasil' : 'gagal');
      return tercatat ? hasil : { ...hasil, peringatanAudit: 'Operasi sistem sudah diproses, tetapi jurnal keamanan gagal diperbarui.' };
    } catch {
      return gagal();
    }
  }

  berlangganan(pendengar: (perubahan: unknown) => void): () => void {
    this.pendengar.add(pendengar);
    return () => this.pendengar.delete(pendengar);
  }

  tutup(): void {
    this.berhentiBackend?.();
    this.berhentiBackend = undefined;
    this.pendengar.clear();
  }
}

/** Membuat host API v1; backend kosong berarti semua fitur tetap tidak didukung. */
export function buatHostPengaturan(
  backend?: BackendPengaturanNative,
  izinkan?: PemeriksaIzinPengaturan,
) {
  return {
    versiApi: 1 as const,
    pengaturan: new HostLayananPengaturan(backend, izinkan),
  };
}
