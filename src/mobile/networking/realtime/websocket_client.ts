/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Phase 39
 * Klien WebSocket Mobile & Penanganan Latar Belakang (Mobile WebSocket Client)
 */

import { LapisanKeamananMobile } from '../security/cloud_security';

export interface KonfigurasiWebSocketMobile {
  url: string;
  protokol?: string[];
  autoReconnect?: boolean;
  jedaReconnectAwalMs?: number;
  jedaReconnectMaksMs?: number;
  intervalHeartbeatMs?: number;
  wajibWssEksternal?: boolean;
  /** Batas pesan masuk dan keluar dalam byte UTF-8. Default 1 MiB, maksimum 16 MiB. */
  maxUkuranPesanByte?: number;
  /** Mengambil tiket WebSocket sekali pakai/berumur pendek dari backend tepercaya. Jangan gunakan refresh token. */
  ambilTiketAutentikasi?: () => Promise<string | undefined>;
  /** Wajibkan tiket dari penyedia di atas sebelum membuka koneksi. */
  autentikasiWajib?: boolean;
}

export type StatusKoneksiWS = 'terputus' | 'menghubungkan' | 'terbuka' | 'ditutup';

function bersihkanObjekJsonAman(nilai: any): any {
  if (nilai === null || typeof nilai !== 'object') return nilai;
  if (Array.isArray(nilai)) return nilai.map(bersihkanObjekJsonAman);
  const hasil: Record<string, any> = {};
  for (const k of Object.keys(nilai)) {
    if (k === '__proto__' || k === 'constructor' || k === 'prototype') continue;
    hasil[k] = bersihkanObjekJsonAman(nilai[k]);
  }
  return hasil;
}

export class KlienWebSocketMobile {
  private url: string;
  private protokol?: string[];
  private socket?: any;
  private status: StatusKoneksiWS = 'terputus';
  private autoReconnect: boolean;
  private jedaReconnectMs: number;
  private readonly jedaReconnectMaksMs: number;
  private readonly intervalHeartbeatMs: number;
  private readonly wajibWssEksternal: boolean;
  private readonly maxUkuranPesanByte: number;
  private readonly ambilTiketAutentikasi?: () => Promise<string | undefined>;
  private readonly autentikasiWajib: boolean;
  private generasiBuka = 0;
  private pengaturHeartbeat?: any;
  private timerReconnect?: any;
  private pendengarPesan: Array<(data: any) => void> = [];
  private pendengarStatus: Array<(status: StatusKoneksiWS) => void> = [];

  constructor(konfigurasi: KonfigurasiWebSocketMobile) {
    const valid = LapisanKeamananMobile.validasiUrlWebSocketAman(
      konfigurasi.url,
      konfigurasi.wajibWssEksternal ?? false
    );
    if (!valid.valid) {
      throw new Error(valid.pesan || `URL WebSocket tidak valid: '${konfigurasi.url}'`);
    }
    this.url = konfigurasi.url;
    this.protokol = konfigurasi.protokol;
    this.autoReconnect = konfigurasi.autoReconnect ?? true;
    this.jedaReconnectMs = konfigurasi.jedaReconnectAwalMs ?? 1000;
    this.jedaReconnectMaksMs = konfigurasi.jedaReconnectMaksMs ?? 30000;
    this.intervalHeartbeatMs = konfigurasi.intervalHeartbeatMs ?? 25000;
    this.wajibWssEksternal = konfigurasi.wajibWssEksternal ?? false;
    this.maxUkuranPesanByte = konfigurasi.maxUkuranPesanByte ?? 1024 * 1024;
    this.ambilTiketAutentikasi = konfigurasi.ambilTiketAutentikasi;
    this.autentikasiWajib = konfigurasi.autentikasiWajib ?? false;
    if (this.autentikasiWajib && !this.ambilTiketAutentikasi) throw new Error('Autentikasi WebSocket wajib memerlukan penyedia tiket koneksi.');
    if (!Number.isSafeInteger(this.maxUkuranPesanByte) || this.maxUkuranPesanByte < 1 || this.maxUkuranPesanByte > 16 * 1024 * 1024) {
      throw new Error('Batas ukuran pesan WebSocket harus berupa bilangan bulat 1 byte hingga 16 MiB.');
    }
  }

  public dapatkanStatus(): StatusKoneksiWS {
    return this.status;
  }

  private percobaanMasihAktif(generasi: number): boolean {
    return generasi === this.generasiBuka && this.status === 'menghubungkan';
  }

  public async buka(): Promise<void> {
    if (this.status === 'terbuka' || this.status === 'menghubungkan') return;
    const generasi = ++this.generasiBuka;
    const cek = LapisanKeamananMobile.validasiUrlWebSocketAman(this.url, this.wajibWssEksternal);
    if (!cek.valid || typeof WebSocket === 'undefined') { this.ubahStatus('terputus'); return; }
    this.ubahStatus('menghubungkan');
    try {
      const protokol = [...(this.protokol || [])];
      if (protokol.some((item) => item.startsWith('nusantara-auth.'))) throw new Error('Subprotokol autentikasi tidak boleh ditentukan langsung.');
      if (this.ambilTiketAutentikasi) {
        const tiket = await this.ambilTiketAutentikasi();
        if (!this.percobaanMasihAktif(generasi)) return;
        if (!tiket || tiket.length < 16 || tiket.length > 4096 || !/^[A-Za-z0-9._~-]+$/.test(tiket)) throw new Error('Tiket WebSocket tidak tersedia atau formatnya tidak valid.');
        protokol.push('nusantara-auth.' + tiket);
      } else if (this.autentikasiWajib) throw new Error('Tiket autentikasi WebSocket wajib tersedia.');
      // Tiket singkat dikirim pada handshake subprotocol, bukan query URL.
      this.socket = protokol.length ? new WebSocket(this.url, protokol) : new WebSocket(this.url);
      const socketAktif = this.socket;
      socketAktif.onopen = () => {
        if (generasi !== this.generasiBuka) { socketAktif.close(); return; }
        this.ubahStatus('terbuka'); this.jedaReconnectMs = 1000; this.mulaiHeartbeat();
      };
      socketAktif.onmessage = (event: any) => this.tanganiPesan(event.data);
      socketAktif.onclose = () => {
        if (socketAktif !== this.socket) return;
        this.ubahStatus('ditutup'); this.hentikanHeartbeat();
        if (this.autoReconnect) this.jadwalkanReconnect();
      };
      socketAktif.onerror = () => {
        if (socketAktif !== this.socket) return;
        this.ubahStatus('terputus'); this.hentikanHeartbeat();
      };
    } catch {
      if (generasi !== this.generasiBuka) return;
      this.ubahStatus('terputus');
      if (this.autoReconnect) this.jadwalkanReconnect();
    }
  }

  public tutup(): void {
    this.generasiBuka++;
    this.autoReconnect = false;
    this.hentikanHeartbeat();
    if (this.timerReconnect) {
      clearTimeout(this.timerReconnect);
      this.timerReconnect = undefined;
    }
    if (this.socket) {
      try {
        this.socket.onopen = null;
        this.socket.onmessage = null;
        this.socket.onclose = null;
        this.socket.onerror = null;
        if (typeof this.socket.close === 'function') {
          this.socket.close();
        }
      } catch {}
      this.socket = undefined;
    }
    this.ubahStatus('ditutup');
  }

  public kirim(pesan: string | object): boolean {
    if (this.status !== 'terbuka') return false;

    let dataTeks: string;
    try {
      dataTeks = typeof pesan === 'string' ? pesan : JSON.stringify(pesan);
    } catch {
      return false;
    }
    if (typeof dataTeks !== 'string' || new TextEncoder().encode(dataTeks).byteLength > this.maxUkuranPesanByte) {
      return false;
    }
    if (!this.socket || typeof this.socket.send !== 'function') return false;
    try {
      this.socket.send(dataTeks);
      return true;
    } catch {
      return false;
    }
  }

  public padaPesan(callback: (data: any) => void): () => void {
    this.pendengarPesan.push(callback);
    return () => {
      const idx = this.pendengarPesan.indexOf(callback);
      if (idx !== -1) this.pendengarPesan.splice(idx, 1);
    };
  }

  public padaStatus(callback: (status: StatusKoneksiWS) => void): () => void {
    this.pendengarStatus.push(callback);
    return () => {
      const idx = this.pendengarStatus.indexOf(callback);
      if (idx !== -1) this.pendengarStatus.splice(idx, 1);
    };
  }

  /**
   * Menangani penangguhan aplikasi saat beralih ke background (menghemat baterai perangkat)
   */
  public tanganiAplikasiKeLatarBelakang(): void {
    this.hentikanHeartbeat();
  }

  /**
   * Menangani pemulihan aplikasi ke foreground
   */
  public tanganiAplikasiKeLatarDepan(): void {
    if (this.status === 'terbuka') {
      this.mulaiHeartbeat();
      this.kirim({ tipe: 'ping', stempelWaktu: Date.now() });
    } else if (this.autoReconnect) {
      this.buka();
    }
  }

  private tanganiPesan(raw: any): void {
    let teks: string;
    try {
      if (typeof raw === 'string') {
        teks = raw;
      } else if (raw instanceof ArrayBuffer) {
        teks = new TextDecoder('utf-8', { fatal: true }).decode(new Uint8Array(raw));
      } else if (ArrayBuffer.isView(raw)) {
        teks = new TextDecoder('utf-8', { fatal: true }).decode(
          new Uint8Array(raw.buffer, raw.byteOffset, raw.byteLength)
        );
      } else {
        // Blob dan tipe payload lain ditolak; pemrosesan tidak boleh diam-diam melewati validasi.
        return;
      }
      if (new TextEncoder().encode(teks).byteLength > this.maxUkuranPesanByte) return;
    } catch {
      // UTF-8 tidak valid atau payload tidak dapat diukur: jangan teruskan ke aplikasi.
      return;
    }

    let diproses: any = teks;
    try {
      diproses = bersihkanObjekJsonAman(JSON.parse(teks));
    } catch {
      // Teks biasa tetap didukung, tetapi JSON yang tampak terpotong/rusak ditolak.
      if (/^\s*[\[{]/.test(teks)) return;
    }

    if (diproses && typeof diproses === 'object' && diproses.tipe === 'pong') return;

    for (const p of this.pendengarPesan) {
      try {
        p(diproses);
      } catch {
        // Tangani galat callback
      }
    }
  }

  private ubahStatus(baru: StatusKoneksiWS): void {
    this.status = baru;
    for (const s of this.pendengarStatus) {
      try {
        s(baru);
      } catch {}
    }
  }

  private mulaiHeartbeat(): void {
    this.hentikanHeartbeat();
    this.pengaturHeartbeat = setInterval(() => {
      if (this.status === 'terbuka') {
        this.kirim({ tipe: 'ping', stempelWaktu: Date.now() });
      }
    }, this.intervalHeartbeatMs);
  }

  private hentikanHeartbeat(): void {
    if (this.pengaturHeartbeat) {
      clearInterval(this.pengaturHeartbeat);
      this.pengaturHeartbeat = undefined;
    }
  }

  private jadwalkanReconnect(): void {
    if (this.timerReconnect) clearTimeout(this.timerReconnect);
    this.timerReconnect = setTimeout(() => {
      if (this.autoReconnect && this.status !== 'terbuka') {
        this.buka();
        this.jedaReconnectMs = Math.min(this.jedaReconnectMs * 1.5, this.jedaReconnectMaksMs);
      }
    }, this.jedaReconnectMs);
  }
}
