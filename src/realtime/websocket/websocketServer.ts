/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Phase 34
 * Server WebSocket Resmi NUSANTARA (Handshake, Keamanan Origin, & Integrasi Event)
 */

import * as http from 'node:http';
import { randomUUID } from 'node:crypto';
import { WebSocketServer, WebSocket as WSSocket } from 'ws';
import { KonfigurasiWebSocket, PesanWebSocket, ProfilPenggunaWS } from '../types';
import { PengelolaKoneksiWebSocket, KoneksiKlienImpl } from './connectionManager';
import { PengelolaRuang } from '../channels/roomManager';
import { BusPeristiwa } from '../event/eventBus';
import type { SaluranPencabutanSesiWebSocket } from './websocketSessionRevocation';
import { verifikasiSesiWebSocket } from './websocketSessionRevocation';
import { PemantauSesiWebSocket } from './websocketSessionMonitor';

export class ServerWebSocketNUSANTARA {
  private wss: WebSocketServer | null = null;
  private readonly pengelolaKoneksi: PengelolaKoneksiWebSocket;
  public readonly pengelolaRuang: PengelolaRuang;
  public readonly busPeristiwa: BusPeristiwa;
  private serverHttpEksternal: http.Server | null = null;
  private sedangBerjalan: boolean = false;
  private readonly profilHandshake = new WeakMap<http.IncomingMessage, ProfilPenggunaWS>();
  private readonly tajukHandshake = new WeakMap<http.IncomingMessage, Record<string, string>>();
  private static readonly AWALAN_TIKET_WS = 'nusantara-auth.';
  private berhentiBerlanggananPencabutan?: () => void | Promise<void>;

  constructor(
    private readonly konfigurasi: KonfigurasiWebSocket = {},
    busPeristiwa?: BusPeristiwa
  ) {
    const intervalVerifikasi = konfigurasi.intervalVerifikasiSesiAktifMs;
    if (intervalVerifikasi !== undefined && (!Number.isFinite(intervalVerifikasi) || intervalVerifikasi < 0)) {
      throw new RangeError('Interval verifikasi sesi harus berupa angka nol atau positif.');
    }
    this.busPeristiwa = busPeristiwa || new BusPeristiwa();
    this.pengelolaRuang = new PengelolaRuang({
      otorisasi: konfigurasi.otorisasiRuang,
    });
    this.pengelolaKoneksi = new PengelolaKoneksiWebSocket(konfigurasi);
  }

  public apakahAktif(): boolean {
    return this.sedangBerjalan;
  }

  public jumlahKoneksi(): number {
    return this.pengelolaKoneksi.hitung();
  }

  /**
   * Menjalankan server WebSocket mandiri pada port dan host tertentu.
   */
  public async mulai(port: number = 8080, host: string = '127.0.0.1'): Promise<{ port: number; host: string }> {
    if (this.sedangBerjalan) {
      return { port, host };
    }

    return new Promise((resolve, reject) => {
      try {
        const batasUkuran = this.konfigurasi.batasUkuranPesanBytes || 1048576; // 1 MB

        this.wss = new WebSocketServer({
          port,
          host,
          path: this.konfigurasi.jalur || '/ws',
          maxPayload: batasUkuran,
          verifyClient: (info, callback) => { void this.verifikasiKlien(info, callback); },
          handleProtocols: (protokol) => {
            const aplikasi = [...protokol].find((item) => !item.startsWith(ServerWebSocketNUSANTARA.AWALAN_TIKET_WS));
            return aplikasi || false;
          },
        });

        this.wss.on('listening', () => {
          this.sedangBerjalan = true;
          this.siapkanPenanganSoket();
          resolve({ port, host });
        });

        this.wss.on('error', (err) => {
          this.sedangBerjalan = false;
          reject(err);
        });
      } catch (err) {
        reject(err);
      }
    });
  }

  /**
   * Mengaitkan server WebSocket ke server HTTP yang sudah berjalan (misal: dari Web Framework).
   */
  public pasangKeServerHTTP(serverHttp: http.Server): void {
    if (this.sedangBerjalan) return;

    this.serverHttpEksternal = serverHttp;
    const batasUkuran = this.konfigurasi.batasUkuranPesanBytes || 1048576;

    this.wss = new WebSocketServer({
      server: serverHttp,
      path: this.konfigurasi.jalur || '/ws',
      maxPayload: batasUkuran,
      verifyClient: (info, callback) => { void this.verifikasiKlien(info, callback); },
      handleProtocols: (protokol) => {
        const aplikasi = [...protokol].find((item) => !item.startsWith(ServerWebSocketNUSANTARA.AWALAN_TIKET_WS));
        return aplikasi || false;
      },
    });

    this.sedangBerjalan = true;
    this.siapkanPenanganSoket();
  }

  /**
   * Menghentikan server WebSocket dan memutus seluruh koneksi aktif secara bersih.
   */
  public async tutup(): Promise<void> {
    if (this.berhentiBerlanggananPencabutan) {
      await this.berhentiBerlanggananPencabutan();
      this.berhentiBerlanggananPencabutan = undefined;
    }
    if (!this.sedangBerjalan || !this.wss) return;

    return new Promise((resolve) => {
      this.pengelolaKoneksi.bersihkan();

      this.wss!.close(() => {
        this.sedangBerjalan = false;
        this.wss = null;
        resolve();
      });
    });
  }

  /**
   * Mengikuti pencabutan sesi dari bus bersama. Setiap instance server harus
   * memasang langganan sendiri agar koneksi di seluruh instance ikut diputus.
   */
  public async ikutiPencabutanSesi(saluran: SaluranPencabutanSesiWebSocket): Promise<void> {
    if (this.berhentiBerlanggananPencabutan) await this.berhentiBerlanggananPencabutan();
    this.berhentiBerlanggananPencabutan = await saluran.berlangganan(async idSesi => {
      try { this.putusSesi(idSesi); } catch { /* pesan invalid tidak memutus layanan */ }
    });
  }

  /** Memutus koneksi pada instance ini yang terikat ke sesi autentikasi tertentu. */
  public putusSesi(idSesi: string): number {
    if (typeof idSesi !== 'string' || !idSesi.trim()) throw new TypeError('idSesi wajib diisi.');
    let jumlah = 0;
    for (const koneksi of this.pengelolaKoneksi.dapatkanSemua()) {
      if (koneksi.profil?.metadata?.idSesi === idSesi) {
        koneksi.putus(4001, 'Sesi autentikasi telah dicabut');
        jumlah++;
      }
    }
    return jumlah;
  }

  /**
   * Menyiarkan pesan ke seluruh klien aktif yang tersambung.
   */
  public siarkan(pesan: any, kecualikanKoneksiId?: string): number {
    return this.pengelolaRuang.siarkanKeSemua(
      this.pengelolaKoneksi.dapatkanSemua(),
      pesan,
      kecualikanKoneksiId
    );
  }

  /**
   * Mengirim pesan khusus ke ruang tertentu.
   */
  public kirimKeRuang(namaRuang: string, pesan: any, kecualikanKoneksiId?: string): number {
    return this.pengelolaRuang.kirimKeRuang(namaRuang, pesan, kecualikanKoneksiId);
  }

  /**
   * Validasi asal origin klien berdasarkan konfigurasi whitelist.
   */
  public validasiOrigin(origin: string): boolean {
    const daftar = this.konfigurasi.asalDiizinkan || (this.konfigurasi as any).originDiizinkan;
    if (!daftar || daftar.length === 0) return true;
    return daftar.some((a: string) => a === '*' || a.toLowerCase() === origin.toLowerCase());
  }

  /**
   * Validasi ukuran pesan terhadap batas maksimal yang diizinkan.
   */
  public validasiUkuranPesan(ukuranByte: number): boolean {
    const batas = this.konfigurasi.batasUkuranPesanBytes || (this.konfigurasi as any).maksUkuranPesanByte || 1048576;
    return ukuranByte <= batas;
  }

  /**
   * Mengirim pesan langsung ke koneksi tertentu berdasarkan ID.
   */
  public kirimKeKoneksi(idKoneksi: string, pesan: any): boolean {
    const k = this.pengelolaKoneksi.dapatkan(idKoneksi);
    if (!k || k.status !== 'terbuka') return false;

    const data = typeof pesan === 'string' ? pesan : JSON.stringify(pesan);
    k.kirim(data);
    return true;
  }

  private async verifikasiKlien(
    info: { origin: string; secure: boolean; req: http.IncomingMessage },
    callback: (res: boolean, code?: number, message?: string) => void
  ): Promise<void> {
    const batasKoneksi = this.konfigurasi.batasKoneksiMaksimal || 1000;
    if (this.pengelolaKoneksi.hitung() >= batasKoneksi) { callback(false, 503, 'Batas koneksi server telah tercapai'); return; }
    if (this.konfigurasi.pemeriksaPenerimaanKoneksi) {
      try {
        if (await this.konfigurasi.pemeriksaPenerimaanKoneksi() !== true) { callback(false, 503, 'Node realtime sedang tidak menerima koneksi baru'); return; }
      } catch { callback(false, 503, 'Status kesiapan node realtime tidak dapat diverifikasi'); return; }
    }
    if (this.konfigurasi.asalDiizinkan?.length) {
      const asal = info.origin || info.req.headers.origin;
      if (!asal || !this.konfigurasi.asalDiizinkan.some((a) => a === '*' || a.toLowerCase() === String(asal).toLowerCase())) {
        callback(false, 403, 'Origin tidak diizinkan oleh kebijakan keamanan'); return;
      }
    }
    if ((this.konfigurasi.otentikasiWajib || this.konfigurasi.pemeriksaSesiAktif) && !this.konfigurasi.autentikator) {
      callback(false, 503, 'Autentikator wajib dikonfigurasi untuk pemeriksaan sesi utama'); return;
    }
    if (this.konfigurasi.autentikator) {
      const token = this.ambilTokenHandshake(info.req);
      if (!token) { callback(false, 401, 'Tiket autentikasi WebSocket wajib disertakan'); return; }
      try {
        const headersRecord: Record<string, string> = {};
        for (const [k, v] of Object.entries(info.req.headers)) if (v) headersRecord[k] = Array.isArray(v) ? v.join(', ') : v;
        const profil = await this.konfigurasi.autentikator(token, headersRecord);
        if (!profil || !profil.idPengguna) { callback(false, 401, 'Tiket autentikasi WebSocket tidak sah atau kedaluwarsa'); return; }
        const sesiAktif = await verifikasiSesiWebSocket(
          profil,
          this.konfigurasi.pemeriksaSesiAktif,
          headersRecord
        );
        if (!sesiAktif) { callback(false, 401, 'Sesi utama telah dicabut atau tidak aktif'); return; }
        this.profilHandshake.set(info.req, profil);
        this.tajukHandshake.set(info.req, headersRecord);
      } catch { callback(false, 401, 'Verifikasi tiket autentikasi WebSocket gagal'); return; }
    }
    callback(true);
  }

  private ambilTokenHandshake(req: http.IncomingMessage): string | undefined {
    const bearer = /^Bearer\\s+(.+)$/i.exec(req.headers.authorization || '');
    if (bearer?.[1]) return bearer[1].trim();
    const header = req.headers['sec-websocket-protocol'];
    const daftar = (Array.isArray(header) ? header.join(',') : header || '').split(',').map((x) => x.trim());
    const tiket = daftar.filter((x) => x.startsWith(ServerWebSocketNUSANTARA.AWALAN_TIKET_WS));
    if (tiket.length !== 1) return undefined;
    const token = tiket[0].slice(ServerWebSocketNUSANTARA.AWALAN_TIKET_WS.length);
    return token.length >= 16 && token.length <= 4096 && /^[A-Za-z0-9._~-]+$/.test(token) ? token : undefined;
  }

  private siapkanPenanganSoket(): void {
    if (!this.wss) return;

    this.wss.on('connection', async (rawSocket: WSSocket, req: http.IncomingMessage) => {
      const ip = (req.socket.remoteAddress || '127.0.0.1').replace(/^.*:/, '');

      // Profil sudah diverifikasi sebelum HTTP Upgrade.
      const profil = this.profilHandshake.get(req);
      const tajuk = this.tajukHandshake.get(req) || {};

      const koneksi = this.pengelolaKoneksi.daftarkan(rawSocket, ip, profil);
      let hentikanPemantauan: (() => void) | undefined;
      if (profil && this.konfigurasi.pemeriksaSesiAktif) {
        const interval = this.konfigurasi.intervalVerifikasiSesiAktifMs ?? 30000;
        if (interval > 0) {
          const pemantau = new PemantauSesiWebSocket({
            profil, tajuk,
            pemeriksa: this.konfigurasi.pemeriksaSesiAktif,
            intervalMs: interval,
            putus: () => koneksi.putus(4001, 'Sesi autentikasi tidak lagi aktif'),
          });
          hentikanPemantauan = pemantau.mulai();
        }
      }

      // Terbitkan event lokal
      this.busPeristiwa.terbitkan('ws:koneksi_baru', {
        idKoneksi: koneksi.id,
        ip: koneksi.ipKlien,
        profil: koneksi.profil,
      });

      // Tangani Pong
      rawSocket.on('pong', () => {
        koneksi.sentuhAktivitas();
      });

      // Tangani Pesan Masuk
      rawSocket.on('message', async (data: Buffer | string, isBinary: boolean) => {
        koneksi.sentuhAktivitas();

        if (!koneksi.periksaRateLimit()) {
          koneksi.kirim(JSON.stringify({
            tipe: 'sistem',
            pesan: 'Batas laju pesan terlampaui (Rate limit exceeded)',
            stempelWaktu: Date.now(),
          }));
          return;
        }

        if (isBinary) {
          this.busPeristiwa.terbitkan('ws:pesan_biner', {
            idKoneksi: koneksi.id,
            ukuran: data.length,
          });
          return;
        }

        const teks = data.toString('utf-8');
        try {
          const pesanObj: PesanWebSocket = JSON.parse(teks);

          // Penanganan gabung ruang
          if (pesanObj.tipe === 'sistem' && pesanObj.acara === 'gabung_ruang' && pesanObj.ruang) {
            const sukses = await this.pengelolaRuang.gabungRuang(koneksi, pesanObj.ruang);
            koneksi.kirim(JSON.stringify({
              tipe: 'sistem',
              acara: 'respon_gabung',
              ruang: pesanObj.ruang,
              sukses,
            }));
            return;
          }

          // Penanganan keluar ruang
          if (pesanObj.tipe === 'sistem' && pesanObj.acara === 'keluar_ruang' && pesanObj.ruang) {
            const sukses = this.pengelolaRuang.keluarRuang(koneksi, pesanObj.ruang);
            koneksi.kirim(JSON.stringify({
              tipe: 'sistem',
              acara: 'respon_keluar',
              ruang: pesanObj.ruang,
              sukses,
            }));
            return;
          }

          // Sinkronisasi riwayat ruang hanya tersedia untuk sesi terautentikasi.
          if (pesanObj.tipe === 'sistem' && pesanObj.acara === 'sinkronkan_ruang') {
            const koordinator = this.konfigurasi.koordinatorSinkronisasiRealtime;
            const permintaan = pesanObj.data as { ruang?: unknown; cursor?: unknown } | null;
            if (!koneksi.profil || !koordinator) {
              koneksi.kirim(JSON.stringify({ tipe: 'sistem', acara: 'sinkronisasi_gagal', kode: 'TIDAK_DIKONFIGURASI' }));
              return;
            }
            if (!permintaan || !Array.isArray(permintaan.ruang) || !permintaan.cursor ||
                typeof permintaan.cursor !== 'object' || Array.isArray(permintaan.cursor) ||
                permintaan.ruang.length < 1 || permintaan.ruang.length > 100 ||
                permintaan.ruang.some((r: unknown) => typeof r !== 'string' || !r.trim() || r.trim().length > 100 ||
                  /[\x00-\x1f\x7f]/.test(r) || !this.pengelolaRuang.apakahAnggota(r, koneksi.id))) {
              koneksi.kirim(JSON.stringify({ tipe: 'sistem', acara: 'sinkronisasi_gagal', kode: 'PERMINTAAN_TIDAK_VALID_ATAU_RUANG_BELUM_DIIKUTI' }));
              return;
            }
            const ruangNormal = (permintaan.ruang as string[]).map(r => r.trim().toLowerCase());
            const cursorMasuk = permintaan.cursor as Record<string, number>;
            const cursorNormal: Record<string, number> = {};
            (permintaan.ruang as string[]).forEach((r, i) => {
              const nama = ruangNormal[i];
              cursorNormal[nama] = cursorMasuk[r] ?? cursorMasuk[nama] ?? 0;
            });
            try {
              const hasil = await koordinator.sinkronkan({
                prinsipal: koneksi.profil,
                ruang: ruangNormal,
                cursor: cursorNormal,
              }, {
                kirimSnapshot: ({ ruang, snapshot }) => koneksi.kirim(JSON.stringify({
                  tipe: 'sistem', acara: 'snapshot_ruang', ruang, snapshot,
                })),
                kirimPesan: ({ tahap, pesan }) => koneksi.kirim(JSON.stringify({
                  tipe: 'event', acara: 'pesan_realtime', ruang: pesan.ruang,
                  data: pesan, tahap, stempelWaktu: Date.now(),
                })),
              });
              koneksi.kirim(JSON.stringify({ tipe: 'sistem', acara: 'sinkronisasi_selesai', hasil }));
            } catch {
              koneksi.kirim(JSON.stringify({ tipe: 'sistem', acara: 'sinkronisasi_gagal', kode: 'PEMULIHAN_GAGAL' }));
            }
            return;
          }

          // Inbox idempoten opsional: aktif hanya untuk event dari sesi terautentikasi.
          const inbox = this.konfigurasi.kotakMasukIdempotenRealtime;
          if (pesanObj.tipe === 'event' && inbox) {
            const idPesan = pesanObj.idPesan;
            const ruangPesan = typeof pesanObj.ruang === 'string' && pesanObj.ruang.trim()
              ? pesanObj.ruang.trim()
              : 'pribadi';
            if (!koneksi.profil || typeof idPesan !== 'string' ||
                !idPesan.trim() || idPesan !== idPesan.trim() || idPesan.length > 128 ||
                /[\\x00-\\x1f\\x7f]/.test(idPesan) ||
                ruangPesan.length > 128 || /[\\x00-\\x1f\\x7f]/.test(ruangPesan)) {
              koneksi.kirim(JSON.stringify({
                tipe: 'sistem', acara: 'pesan_ditolak',
                kode: 'IDEMPOTENSI_MEMBUTUHKAN_SESI_DAN_ID_PESAN_VALID',
                idPesan: typeof idPesan === 'string' ? idPesan : undefined,
              }));
              return;
            }
            const ruangInbox = `pengguna:${koneksi.profil.idPengguna}:ruang:${ruangPesan}`;
            const tokenWorker = randomUUID();
            try {
              const status = await inbox.klaim({ ruang: ruangInbox, id: idPesan, token: tokenWorker });
              if (status === 'selesai') {
                koneksi.kirim(JSON.stringify({ tipe: 'sistem', acara: 'pesan_diakui', status: 'duplikat', idPesan }));
                return;
              }
              if (status === 'sedang_diproses') {
                koneksi.kirim(JSON.stringify({ tipe: 'sistem', acara: 'pesan_diakui', status: 'sedang_diproses', idPesan }));
                return;
              }
              try {
                await this.busPeristiwa.terbitkan('ws:pesan', {
                  idKoneksi: koneksi.id,
                  idPesan,
                  pesan: pesanObj,
                  profil: koneksi.profil,
                });
              } catch (galat) {
                try { await inbox.lepas({ ruang: ruangInbox, id: idPesan, token: tokenWorker }); } catch { /* retry setelah lease jika Redis terputus */ }
                koneksi.kirim(JSON.stringify({ tipe: 'sistem', acara: 'pesan_gagal', kode: 'PENERBITAN_GAGAL', idPesan }));
                return;
              }
              const selesai = await inbox.tandaiSelesai({ ruang: ruangInbox, id: idPesan, token: tokenWorker });
              koneksi.kirim(JSON.stringify({
                tipe: 'sistem', acara: 'pesan_diakui',
                status: selesai ? 'diterima' : 'hasil_tidak_dapat_dikonfirmasi',
                idPesan,
              }));
            } catch {
              koneksi.kirim(JSON.stringify({ tipe: 'sistem', acara: 'pesan_gagal', kode: 'INBOX_TIDAK_TERSEDIA', idPesan }));
            }
            return;
          }

          // Teruskan sebagai event ke bus peristiwa
          await this.busPeristiwa.terbitkan('ws:pesan', {
            idKoneksi: koneksi.id,
            pesan: pesanObj,
            profil: koneksi.profil,
          });
        } catch {
          // Pesan teks biasa bukan JSON
          await this.busPeristiwa.terbitkan('ws:pesan_teks', {
            idKoneksi: koneksi.id,
            teks,
          });
        }
      });

      // Tangani Tutup
      rawSocket.on('close', () => {
        hentikanPemantauan?.();
        this.pengelolaRuang.keluarDariSemuaRuang(koneksi);
        this.pengelolaKoneksi.hapus(koneksi.id);
        this.busPeristiwa.terbitkan('ws:koneksi_putus', {
          idKoneksi: koneksi.id,
        });
      });

      // Tangani Galat Soket
      rawSocket.on('error', (err) => {
        this.busPeristiwa.terbitkan('ws:galat', {
          idKoneksi: koneksi.id,
          pesan: err.message,
        });
      });
    });
  }
}
