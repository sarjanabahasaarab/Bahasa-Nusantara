/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 481 — penghubung kotak keluar ke transport WebSocket dan reconnect.
 */
import {
  KotakKeluarPesanWebSocket,
  type PengakuanPesanWebSocket,
  type PesanTertundaWebSocket,
} from './websocketClientOutbox';

export interface TransportOutboxWebSocket {
  siap(): boolean;
  kirim(frame: string): void;
  saatPesan(penangan: (frame: string) => void): () => void;
  saatTutup(penangan: () => void): () => void;
}

export interface HasilKirimOutboxWebSocket {
  pesan: PesanTertundaWebSocket;
  antreanDikirim: number;
  antreanGagal: number;
}

/**
 * Menjembatani lifecycle transport (termasuk hasil buka ulang dari reconnect
 * manager) dengan outbox. Pasang transport setiap kali handshake berhasil.
 */
export class PenghubungOutboxTransportWebSocket {
  private transport?: TransportOutboxWebSocket;
  private identitasAktif?: string;
  private lepasPesan?: () => void;
  private lepasTutup?: () => void;
  private generasi = 0;
  private prosesFlush?: Promise<{ dikirim: number; gagal: number }>;
  private mintaFlush = false;

  constructor(private readonly outbox: KotakKeluarPesanWebSocket) {
    if (!outbox || typeof outbox.masukkan !== 'function' ||
        typeof outbox.kirimTertunda !== 'function' ||
        typeof outbox.tanganiPengakuan !== 'function') {
      throw new TypeError('Kotak keluar WebSocket yang valid wajib disediakan.');
    }
  }

  /** Dipanggil oleh callback bukaKoneksi setelah koneksi benar-benar terbuka. */
  public pasang(identitasPengguna: string, transport: TransportOutboxWebSocket): void {
    if (typeof identitasPengguna !== 'string' || !identitasPengguna.trim() ||
        identitasPengguna !== identitasPengguna.trim() ||
        /[\x00-\x1f\x7f]/.test(identitasPengguna)) {
      throw new TypeError('Identitas pengguna tidak valid.');
    }
    if (!transport || typeof transport.siap !== 'function' ||
        typeof transport.kirim !== 'function' ||
        typeof transport.saatPesan !== 'function' ||
        typeof transport.saatTutup !== 'function') {
      throw new TypeError('Transport WebSocket tidak memenuhi kontrak.');
    }
    this.lepasTransport();
    const generasi = ++this.generasi;
    this.transport = transport;
    this.identitasAktif = identitasPengguna;
    this.lepasPesan = transport.saatPesan(frame => {
      if (generasi !== this.generasi) return;
      void this.prosesFrame(identitasPengguna, frame);
    });
    this.lepasTutup = transport.saatTutup(() => {
      if (generasi !== this.generasi) return;
      this.lepasTransport();
    });
    void this.flush();
  }

  /** Dipanggil ketika sesi logout/berganti akun atau reconnect dihentikan. */
  public lepasTransport(): void {
    this.generasi++;
    try { this.lepasPesan?.(); } catch { /* listener mungkin telah dilepas */ }
    try { this.lepasTutup?.(); } catch { /* listener mungkin telah dilepas */ }
    this.lepasPesan = undefined;
    this.lepasTutup = undefined;
    this.transport = undefined;
    this.identitasAktif = undefined;
  }

  /** Simpan dahulu, lalu kirim melalui koneksi aktif bila tersedia. */
  public async kirimBaru(input: {
    identitasPengguna: string;
    acara: string;
    ruang: string;
    data: unknown;
  }): Promise<HasilKirimOutboxWebSocket> {
    if (this.identitasAktif && this.identitasAktif !== input.identitasPengguna) {
      throw new Error('Sesi aktif berbeda; pesan tidak boleh dikirim lintas identitas.');
    }
    const pesan = await this.outbox.masukkan(input);
    const hasil = await this.flush();
    return { pesan, antreanDikirim: hasil.dikirim, antreanGagal: hasil.gagal };
  }

  /** Meminta flush; permintaan yang datang saat flush berjalan tidak hilang. */
  public async flush(): Promise<{ dikirim: number; gagal: number }> {
    if (this.prosesFlush) {
      this.mintaFlush = true;
      return this.prosesFlush;
    }
    const proses = (async () => {
      let dikirim = 0;
      let gagal = 0;
      do {
        this.mintaFlush = false;
        const transport = this.transport;
        const identitas = this.identitasAktif;
        if (!transport || !identitas || !transport.siap()) break;
        const hasil = await this.outbox.kirimTertunda(identitas, async pesan => {
          // Jangan mengirim jika koneksi diganti saat daftar antrean sedang diproses.
          if (transport !== this.transport || !transport.siap()) {
            throw new Error('Transport WebSocket tidak lagi aktif.');
          }
          transport.kirim(JSON.stringify({
            tipe: 'event',
            idPesan: pesan.idPesan,
            acara: pesan.acara,
            ruang: pesan.ruang,
            data: pesan.data,
          }));
        });
        dikirim += hasil.dikirim;
        gagal += hasil.gagal;
      } while (this.mintaFlush);
      return { dikirim, gagal };
    })();
    this.prosesFlush = proses;
    try { return await proses; }
    finally { if (this.prosesFlush === proses) this.prosesFlush = undefined; }
  }

  private async prosesFrame(identitas: string, frame: string): Promise<void> {
    if (identitas !== this.identitasAktif || typeof frame !== 'string') return;
    let pesan: unknown;
    try { pesan = JSON.parse(frame); } catch { return; }
    if (!pesan || typeof pesan !== 'object') return;
    const objek = pesan as Record<string, unknown>;
    if (objek.tipe !== 'sistem' || objek.acara !== 'pesan_diakui') return;
    const pengakuan: PengakuanPesanWebSocket = {
      acara: 'pesan_diakui',
      idPesan: typeof objek.idPesan === 'string' ? objek.idPesan : '',
      status: objek.status as PengakuanPesanWebSocket['status'],
    };
    const dihapus = await this.outbox.tanganiPengakuan(identitas, pengakuan);
    // ACK nonfinal/ambigu tetap berada di outbox; retry akan terjadi saat
    // transport reconnect atau saat host meminta flush lagi.
    if (!dihapus && (pengakuan.status === 'sedang_diproses' ||
        pengakuan.status === 'hasil_tidak_dapat_dikonfirmasi')) return;
  }
}
