/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 480 — kotak keluar persisten untuk pengiriman WebSocket idempoten.
 */

/** Pesan yang belum memperoleh ACK final dari server. */
export interface PesanTertundaWebSocket {
  idPesan: string;
  identitasPengguna: string;
  acara: string;
  ruang: string;
  data: unknown;
  dibuatPada: number;
  percobaan: number;
}

export interface PenyimpananPesanTertundaWebSocket {
  /** Implementasi harus menyimpan secara tahan-restart dan mengisolasi identitas pengguna. */
  simpan(pesan: PesanTertundaWebSocket): Promise<void>;
  daftar(identitasPengguna: string): Promise<PesanTertundaWebSocket[]>;
  hapus(identitasPengguna: string, idPesan: string): Promise<boolean>;
}

export type StatusPengakuanPesanWebSocket =
  | 'diterima'
  | 'duplikat'
  | 'sedang_diproses'
  | 'hasil_tidak_dapat_dikonfirmasi';

export interface PengakuanPesanWebSocket {
  acara: 'pesan_diakui';
  idPesan: string;
  status: StatusPengakuanPesanWebSocket;
}

export interface OpsiKotakKeluarWebSocket {
  penyimpanan: PenyimpananPesanTertundaWebSocket;
  buatIdPesan: () => string;
  sekarang?: () => number;
}

export type KirimPesanTertundaWebSocket = (pesan: PesanTertundaWebSocket) => Promise<void>;

function teksValid(nilai: unknown, nama: string, maksimum = 128): asserts nilai is string {
  if (typeof nilai !== 'string' || !nilai.trim() || nilai !== nilai.trim() ||
      nilai.length > maksimum || /[\x00-\x1f\x7f]/.test(nilai)) {
    throw new TypeError(`${nama} tidak valid.`);
  }
}

function salinPesan(pesan: PesanTertundaWebSocket): PesanTertundaWebSocket {
  return { ...pesan };
}

/**
 * Outbox tidak menghapus pesan saat socket hanya berhasil mengirim frame.
 * Pesan baru dihapus setelah ACK diterima/duplikat untuk ID yang sama.
 */
export class KotakKeluarPesanWebSocket {
  private sedangMengirim = false;
  private readonly sekarang: () => number;

  constructor(private readonly opsi: OpsiKotakKeluarWebSocket) {
    if (!opsi?.penyimpanan || typeof opsi.penyimpanan.simpan !== 'function' ||
        typeof opsi.penyimpanan.daftar !== 'function' ||
        typeof opsi.penyimpanan.hapus !== 'function' ||
        typeof opsi.buatIdPesan !== 'function') {
      throw new TypeError('Penyimpanan persisten dan pembuat ID pesan wajib disediakan.');
    }
    this.sekarang = opsi.sekarang ?? Date.now;
  }

  /** Membuat satu ID untuk tindakan pengguna dan menyimpannya sebelum dikirim. */
  public async masukkan(input: {
    identitasPengguna: string;
    acara: string;
    ruang: string;
    data: unknown;
  }): Promise<PesanTertundaWebSocket> {
    teksValid(input?.identitasPengguna, 'Identitas pengguna');
    teksValid(input?.acara, 'Nama acara');
    teksValid(input?.ruang, 'Nama ruang', 100);
    const idPesan = this.opsi.buatIdPesan();
    teksValid(idPesan, 'ID pesan');
    const pesan: PesanTertundaWebSocket = {
      idPesan,
      identitasPengguna: input.identitasPengguna,
      acara: input.acara,
      ruang: input.ruang,
      data: input.data,
      dibuatPada: this.sekarang(),
      percobaan: 0,
    };
    await this.opsi.penyimpanan.simpan(salinPesan(pesan));
    return salinPesan(pesan);
  }

  /**
   * Mengirim ulang semua pesan pending milik identitas aktif. Setiap retry
   * mempertahankan idPesan; kegagalan satu pesan tidak menghapus pesan lain.
   */
  public async kirimTertunda(
    identitasPengguna: string,
    kirim: KirimPesanTertundaWebSocket,
  ): Promise<{ dikirim: number; gagal: number }> {
    teksValid(identitasPengguna, 'Identitas pengguna');
    if (typeof kirim !== 'function') throw new TypeError('Fungsi pengirim wajib tersedia.');
    if (this.sedangMengirim) return { dikirim: 0, gagal: 0 };
    this.sedangMengirim = true;
    let dikirim = 0;
    let gagal = 0;
    try {
      const daftar = await this.opsi.penyimpanan.daftar(identitasPengguna);
      for (const tersimpan of daftar) {
        // Jangan pernah mengirim record yang bocor dari ruang identitas lain.
        if (tersimpan.identitasPengguna !== identitasPengguna) continue;
        const pesan = salinPesan(tersimpan);
        try {
          await kirim(pesan);
          pesan.percobaan++;
          await this.opsi.penyimpanan.simpan(pesan);
          dikirim++;
        } catch {
          gagal++;
        }
      }
      return { dikirim, gagal };
    } finally {
      this.sedangMengirim = false;
    }
  }

  /** ACK hanya boleh menghapus pesan yang ID dan identitasnya cocok. */
  public async tanganiPengakuan(
    identitasPengguna: string,
    pengakuan: PengakuanPesanWebSocket,
  ): Promise<boolean> {
    teksValid(identitasPengguna, 'Identitas pengguna');
    if (!pengakuan || pengakuan.acara !== 'pesan_diakui' ||
        typeof pengakuan.idPesan !== 'string' || !pengakuan.idPesan.trim()) return false;
    if (pengakuan.status === 'sedang_diproses' ||
        pengakuan.status === 'hasil_tidak_dapat_dikonfirmasi') return false;
    if (pengakuan.status !== 'diterima' && pengakuan.status !== 'duplikat') return false;
    const daftar = await this.opsi.penyimpanan.daftar(identitasPengguna);
    if (!daftar.some(p => p.identitasPengguna === identitasPengguna && p.idPesan === pengakuan.idPesan)) {
      return false;
    }
    return this.opsi.penyimpanan.hapus(identitasPengguna, pengakuan.idPesan);
  }

  public async jumlahTertunda(identitasPengguna: string): Promise<number> {
    teksValid(identitasPengguna, 'Identitas pengguna');
    const daftar = await this.opsi.penyimpanan.daftar(identitasPengguna);
    return daftar.filter(p => p.identitasPengguna === identitasPengguna).length;
  }
}
