/**
 * Fase 450 — layanan Host API untuk keamanan perangkat akun.
 *
 * Identitas pengguna dan sesi hanya berasal dari resolver autentikasi tepercaya
 * milik host. Renderer tidak dapat memasok atau mengganti identitas tersebut.
 */
import type {
  IdentitasSesiTerverifikasiWebSocket,
  PengelolaPerangkatSesiWebSocket,
} from '../../realtime/websocket/websocketDeviceSessionManager';

export interface IdentitasAkunHost {
  readonly idPengguna: string;
  readonly idSesi: string;
}

export interface PerangkatAkunPublik {
  readonly idPerangkat: string;
  readonly namaPerangkat: string;
  readonly platform: string;
  readonly versiAplikasi?: string;
  readonly dibuatPada: number;
  readonly terakhirAktifPada: number;
  readonly kedaluwarsaPada: number;
  readonly perangkatSaatIni: boolean;
}

export interface HasilDaftarPerangkatHost {
  berhasil: boolean;
  perangkat: PerangkatAkunPublik[];
  pesan?: string;
}

export interface HasilPencabutanPerangkatHost {
  berhasil: boolean;
  dicabut: number;
  gagal: number;
  pesan?: string;
}

export interface OpsiHostManajemenPerangkat {
  pengelola: PengelolaPerangkatSesiWebSocket;
  identitasTerverifikasi: () => IdentitasAkunHost | Promise<IdentitasAkunHost>;
}

function validasiIdentitas(value: IdentitasAkunHost): IdentitasSesiTerverifikasiWebSocket {
  if (!value || typeof value.idPengguna !== 'string' || !value.idPengguna.trim() ||
      typeof value.idSesi !== 'string' || !value.idSesi.trim()) {
    throw new Error('Sesi akun tidak terautentikasi.');
  }
  return { idPengguna: value.idPengguna, idSesi: value.idSesi };
}

/** API aman untuk UI: tidak pernah mengirim ID sesi atau ID pengguna ke renderer. */
export class HostManajemenPerangkat {
  constructor(private readonly opsi: OpsiHostManajemenPerangkat) {
    if (!opsi?.pengelola || typeof opsi.identitasTerverifikasi !== 'function') {
      throw new TypeError('Pengelola perangkat dan resolver identitas wajib tersedia.');
    }
  }

  async daftar(): Promise<HasilDaftarPerangkatHost> {
    try {
      const sesi = validasiIdentitas(await this.opsi.identitasTerverifikasi());
      const daftar = await this.opsi.pengelola.daftarPerangkat(sesi);
      return {
        berhasil: true,
        perangkat: daftar.map(item => ({
          idPerangkat: item.idPerangkat,
          namaPerangkat: item.namaPerangkat,
          platform: item.platform,
          ...(item.versiAplikasi ? { versiAplikasi: item.versiAplikasi } : {}),
          dibuatPada: item.dibuatPada,
          terakhirAktifPada: item.terakhirAktifPada,
          kedaluwarsaPada: item.kedaluwarsaPada,
          perangkatSaatIni: item.idSesi === sesi.idSesi,
        })),
      };
    } catch {
      return { berhasil: false, perangkat: [], pesan: 'Daftar perangkat tidak dapat dimuat. Periksa sesi dan layanan keamanan akun.' };
    }
  }

  async cabutPerangkat(idPerangkat: string): Promise<HasilPencabutanPerangkatHost> {
    if (typeof idPerangkat !== 'string' || !/^[a-zA-Z0-9._-]{1,128}$/.test(idPerangkat)) {
      return { berhasil: false, dicabut: 0, gagal: 0, pesan: 'ID perangkat tidak valid.' };
    }
    try {
      const sesi = validasiIdentitas(await this.opsi.identitasTerverifikasi());
      const hasil = await this.opsi.pengelola.cabutPerangkat(sesi, idPerangkat);
      return { ...hasil, berhasil: hasil.gagal === 0, ...(hasil.gagal ? { pesan: 'Sebagian sesi gagal dicabut; coba periksa ulang.' } : {}) };
    } catch {
      return { berhasil: false, dicabut: 0, gagal: 1, pesan: 'Pencabutan perangkat gagal. Sesi tetap dipertahankan jika otorisasi tidak berhasil dicabut.' };
    }
  }

  async cabutPerangkatLain(): Promise<HasilPencabutanPerangkatHost> {
    try {
      const sesi = validasiIdentitas(await this.opsi.identitasTerverifikasi());
      const hasil = await this.opsi.pengelola.cabutSemuaPerangkat(sesi, true);
      return { ...hasil, berhasil: hasil.gagal === 0, ...(hasil.gagal ? { pesan: 'Sebagian sesi gagal dicabut; coba periksa ulang.' } : {}) };
    } catch {
      return { berhasil: false, dicabut: 0, gagal: 1, pesan: 'Pencabutan perangkat lain gagal. Sesi saat ini tidak diubah.' };
    }
  }
}
