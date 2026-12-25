/**
 * Fase 390 — backend Pengaturan Linux berbasis utilitas sistem yang diizinkan.
 *
 * Tidak menjalankan shell, tidak memakai sudo, dan tidak menerima nama program
 * atau argumen bebas dari renderer. Kapabilitas hanya diterbitkan jika perintah
 * sistem tersedia serta nilai perangkat dapat dibaca.
 */
import { spawnSync } from 'node:child_process';
import type {
  KapabilitasPengaturan,
  NilaiPengaturan,
  PengaturanKunci,
  StatusLayanan,
} from '../../desktop/settings/layanan-pengaturan';
import type { BackendPengaturanNative } from './host-layanan-pengaturan';

export interface HasilPerintahPengaturanLinux {
  status: number | null;
  stdout: string;
}

export type JalankanPerintahPengaturanLinux = (
  perintah: string,
  argumen: readonly string[],
) => HasilPerintahPengaturanLinux;

export interface OpsiBackendPengaturanLinux {
  platform?: string;
  jalankan?: JalankanPerintahPengaturanLinux;
}

const gagal = (pesan = 'Perintah sistem gagal atau layanan perangkat tidak tersedia.'): StatusLayanan<NilaiPengaturan> => ({
  berhasil: false,
  kode: 'LAYANAN_GAGAL',
  pesan,
});
const tidakDidukung = (): StatusLayanan<NilaiPengaturan> => ({
  berhasil: false,
  kode: 'TIDAK_DIDUKUNG',
  pesan: 'Pengaturan ini belum didukung oleh backend Linux.',
});

function jalankanAman(perintah: string, argumen: readonly string[]): HasilPerintahPengaturanLinux {
  try {
    const hasil = spawnSync(perintah, [...argumen], {
      encoding: 'utf8',
      timeout: 3000,
      maxBuffer: 16 * 1024,
      windowsHide: true,
      shell: false,
      stdio: ['ignore', 'pipe', 'pipe'],
    });
    return {
      status: hasil.error ? null : hasil.status,
      stdout: typeof hasil.stdout === 'string' ? hasil.stdout.slice(0, 4096) : '',
    };
  } catch {
    return { status: null, stdout: '' };
  }
}

/**
 * Backend Linux hanya mengelola radio Wi-Fi, radio Bluetooth, dan volume
 * keluaran audio default. Perintah dipanggil langsung tanpa shell.
 */
export class BackendPengaturanLinux implements BackendPengaturanNative {
  private readonly platform: string;
  private readonly jalankan: JalankanPerintahPengaturanLinux;

  constructor(opsi: OpsiBackendPengaturanLinux = {}) {
    this.platform = opsi.platform ?? process.platform;
    this.jalankan = opsi.jalankan ?? jalankanAman;
  }

  private perintahBerhasil(perintah: string, argumen: readonly string[]): HasilPerintahPengaturanLinux {
    if (this.platform !== 'linux') return { status: null, stdout: '' };
    return this.jalankan(perintah, argumen);
  }

  async kapabilitas(): Promise<KapabilitasPengaturan> {
    if (this.platform !== 'linux') return {};
    const hasil = await Promise.all([
      this.baca('wifi'),
      this.baca('bluetooth'),
      this.baca('volume'),
      this.baca('mute'),
      this.baca('mute-mikrofon'),
      this.baca('kecerahan'),
    ]);
    const kunci: PengaturanKunci[] = ['wifi', 'bluetooth', 'volume', 'mute', 'mute-mikrofon', 'kecerahan'];
    const kapabilitas: KapabilitasPengaturan = {};
    hasil.forEach((status, indeks) => {
      if (status.berhasil) kapabilitas[kunci[indeks]] = true;
    });
    return kapabilitas;
  }

  async baca(kunci: PengaturanKunci): Promise<StatusLayanan<NilaiPengaturan>> {
    if (this.platform !== 'linux') return tidakDidukung();
    if (kunci === 'wifi') {
      const hasil = this.perintahBerhasil('nmcli', ['radio', 'wifi']);
      const nilai = hasil.stdout.trim().toLowerCase();
      if (hasil.status !== 0 || !['enabled', 'disabled'].includes(nilai)) return gagal();
      return { berhasil: true, nilai: nilai === 'enabled' };
    }
    if (kunci === 'bluetooth') {
      const hasil = this.perintahBerhasil('bluetoothctl', ['show']);
      if (hasil.status !== 0) return gagal();
      const cocok = hasil.stdout.match(/^\s*Powered:\s*(yes|no)\s*$/im);
      if (!cocok) return gagal();
      return { berhasil: true, nilai: cocok[1].toLowerCase() === 'yes' };
    }
    if (kunci === 'volume') {
      const hasil = this.perintahBerhasil('wpctl', ['get-volume', '@DEFAULT_AUDIO_SINK@']);
      if (hasil.status !== 0) return gagal();
      const cocok = hasil.stdout.match(/Volume:\s*(0(?:\.\d+)?|1(?:\.0+)?)/i);
      if (!cocok) return gagal();
      const fraksi = Number(cocok[1]);
      if (!Number.isFinite(fraksi) || fraksi < 0 || fraksi > 1) return gagal();
      return { berhasil: true, nilai: Math.round(fraksi * 100) };
    }
    if (kunci === 'mute') {
      const hasil = this.perintahBerhasil('wpctl', ['get-volume', '@DEFAULT_AUDIO_SINK@']);
      if (hasil.status !== 0) return gagal();
      if (/\[MUTED\]/i.test(hasil.stdout)) return { berhasil: true, nilai: true };
      if (/Volume:\s*(?:0(?:\.\d+)?|1(?:\.0+)?)/i.test(hasil.stdout)) return { berhasil: true, nilai: false };
      return gagal('Status mute audio tidak dapat dibaca.');
    }
    if (kunci === 'mute-mikrofon') {
      const hasil = this.perintahBerhasil('wpctl', ['get-volume', '@DEFAULT_AUDIO_SOURCE@']);
      if (hasil.status !== 0) return gagal('Status mikrofon tidak dapat dibaca.');
      if (/\[MUTED\]/i.test(hasil.stdout)) return { berhasil: true, nilai: true };
      if (/Volume:\s*(?:0(?:\.\d+)?|1(?:\.0+)?)/i.test(hasil.stdout)) return { berhasil: true, nilai: false };
      return gagal('Status mute mikrofon tidak dapat dibaca.');
    }
    if (kunci === 'kecerahan') {
      const saatIni = this.perintahBerhasil('brightnessctl', ['get']);
      const maksimum = this.perintahBerhasil('brightnessctl', ['max']);
      if (saatIni.status !== 0 || maksimum.status !== 0) return gagal();
      const nilai = Number(saatIni.stdout.trim());
      const batas = Number(maksimum.stdout.trim());
      if (!Number.isSafeInteger(nilai) || !Number.isSafeInteger(batas) || batas <= 0 || nilai < 0 || nilai > batas) return gagal();
      return { berhasil: true, nilai: Math.round((nilai / batas) * 100) };
    }
    return tidakDidukung();
  }

  async terapkan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<StatusLayanan<NilaiPengaturan>> {
    if (this.platform !== 'linux') return tidakDidukung();
    let perintah: string;
    let argumen: string[];
    if ((kunci === 'wifi' || kunci === 'bluetooth') && typeof nilai === 'boolean') {
      perintah = kunci === 'wifi' ? 'nmcli' : 'bluetoothctl';
      argumen = kunci === 'wifi'
        ? ['radio', 'wifi', nilai ? 'on' : 'off']
        : ['power', nilai ? 'on' : 'off'];
    } else if (kunci === 'volume' && typeof nilai === 'number' && Number.isFinite(nilai) && nilai >= 0 && nilai <= 100) {
      perintah = 'wpctl';
      argumen = ['set-volume', '@DEFAULT_AUDIO_SINK@', (nilai / 100).toFixed(2)];
    } else if (kunci === 'mute' && typeof nilai === 'boolean') {
      perintah = 'wpctl';
      argumen = ['set-mute', '@DEFAULT_AUDIO_SINK@', nilai ? '1' : '0'];
    } else if (kunci === 'mute-mikrofon' && typeof nilai === 'boolean') {
      perintah = 'wpctl';
      argumen = ['set-mute', '@DEFAULT_AUDIO_SOURCE@', nilai ? '1' : '0'];
    } else if (kunci === 'kecerahan' && typeof nilai === 'number' && Number.isInteger(nilai) && nilai >= 0 && nilai <= 100) {
      perintah = 'brightnessctl';
      argumen = ['set', `${Math.round(nilai)}%`];
    } else {
      return { berhasil: false, kode: 'NILAI_TIDAK_VALID', pesan: 'Nilai tidak sesuai dengan pengaturan Linux yang didukung.' };
    }

    const hasil = this.perintahBerhasil(perintah, argumen);
    if (hasil.status !== 0) return gagal();
    const terverifikasi = await this.baca(kunci);
    if (!terverifikasi.berhasil || terverifikasi.nilai !== nilai) return gagal('Perubahan tidak dapat diverifikasi dari layanan sistem.');
    return terverifikasi;
  }
}

/** Factory eksplisit untuk bootstrap host Linux; platform lain tetap fail-closed. */
export function buatBackendPengaturanLinux(opsi: OpsiBackendPengaturanLinux = {}): BackendPengaturanLinux {
  return new BackendPengaturanLinux(opsi);
}
