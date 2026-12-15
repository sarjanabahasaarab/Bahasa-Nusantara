/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 457 — drain node bermasalah dan pengalihan koneksi baru.
 */
import type { StatusKesehatanNodeRealtime } from './websocketNodeHealth';

export interface NodeRealtimeTerdaftar {
  idNode: string;
  alamat: string;
  status: StatusKesehatanNodeRealtime;
  heartbeatPada: number;
  koneksiAktif: number;
  drainManual?: boolean;
}
export interface TujuanKoneksiRealtime {
  idNode: string;
  alamat: string;
}
export interface OpsiPengarahNodeRealtime {
  ambilNode: () => Promise<readonly NodeRealtimeTerdaftar[]>;
  sekarang?: () => number;
  ttlHeartbeatMs: number;
  saatNodeDikecualikan?: (idNode: string, alasan: 'drain-manual' | 'tidak-sehat' | 'heartbeat-kedaluwarsa') => void;
}

/**
 * Memilih node sehat dengan koneksi paling sedikit (round-robin saat seri).
 * Node drain/tidak sehat/heartbeat kedaluwarsa tidak menerima koneksi BARU.
 * Koneksi yang sudah ada tidak disentuh; pengalihan socket aktif memerlukan
 * protokol reconnect klien dan tiket autentikasi baru.
 */
export class PengarahKoneksiNodeRealtime {
  private readonly sekarang: () => number;
  private indeksSeri = 0;
  constructor(private readonly opsi: OpsiPengarahNodeRealtime) {
    if (typeof opsi?.ambilNode !== 'function') throw new TypeError('Sumber daftar node wajib tersedia.');
    if (!Number.isSafeInteger(opsi.ttlHeartbeatMs) || opsi.ttlHeartbeatMs < 1000 || opsi.ttlHeartbeatMs > 300_000)
      throw new RangeError('TTL heartbeat harus 1 detik sampai 5 menit.');
    this.sekarang = opsi.sekarang || Date.now;
  }

  public async pilihNode(): Promise<TujuanKoneksiRealtime> {
    const daftar = await this.opsi.ambilNode();
    if (!Array.isArray(daftar)) throw new TypeError('Daftar node tidak valid.');
    const sekarang = this.sekarang();
    const sehat: NodeRealtimeTerdaftar[] = [];
    for (const node of daftar) {
      if (!node || typeof node.idNode !== 'string' || !node.idNode ||
          typeof node.alamat !== 'string' || !node.alamat ||
          !Number.isSafeInteger(node.heartbeatPada) || !Number.isSafeInteger(node.koneksiAktif) ||
          node.koneksiAktif < 0) continue;
      let alasan: 'drain-manual' | 'tidak-sehat' | 'heartbeat-kedaluwarsa' | undefined;
      if (node.drainManual === true) alasan = 'drain-manual';
      else if (node.status !== 'sehat') alasan = 'tidak-sehat';
      else if (node.heartbeatPada > sekarang || sekarang - node.heartbeatPada > this.opsi.ttlHeartbeatMs)
        alasan = 'heartbeat-kedaluwarsa';
      if (alasan) {
        try { this.opsi.saatNodeDikecualikan?.(node.idNode, alasan); } catch { /* callback observabilitas diisolasi */ }
      } else sehat.push(node);
    }
    if (!sehat.length) throw new Error('Tidak ada node realtime sehat yang siap menerima koneksi baru.');
    const minimum = Math.min(...sehat.map(node => node.koneksiAktif));
    const kandidat = sehat.filter(node => node.koneksiAktif === minimum)
      .sort((a, b) => a.idNode.localeCompare(b.idNode));
    const terpilih = kandidat[this.indeksSeri % kandidat.length];
    this.indeksSeri = (this.indeksSeri + 1) % Number.MAX_SAFE_INTEGER;
    return { idNode: terpilih.idNode, alamat: terpilih.alamat };
  }
}

/** Mengubah status health menjadi drain otomatis tanpa menghapus koneksi/sesi. */
export function buatPengendaliDrainNodeRealtime(opsi: {
  tandaiDrain: (idNode: string, drain: boolean, alasan: string) => Promise<void>;
}) {
  if (typeof opsi?.tandaiDrain !== 'function') throw new TypeError('Penyimpan status drain wajib tersedia.');
  return {
    async perbaruiKesehatan(idNode: string, status: StatusKesehatanNodeRealtime): Promise<void> {
      if (!idNode || typeof idNode !== 'string') throw new TypeError('ID node wajib tersedia.');
      if (status === 'tidak-sehat' || status === 'berhenti') {
        await opsi.tandaiDrain(idNode, true, status);
      } else if (status === 'sehat') {
        // Pemulihan kesehatan tidak otomatis membatalkan drain manual/operator.
        await opsi.tandaiDrain(idNode, false, 'sehat');
      }
    },
  };
}
