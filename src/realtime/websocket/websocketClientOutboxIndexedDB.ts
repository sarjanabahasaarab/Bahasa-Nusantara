/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 482 — adaptor IndexedDB persisten untuk outbox WebSocket browser.
 */
import type {
  PesanTertundaWebSocket,
  PenyimpananPesanTertundaWebSocket,
} from './websocketClientOutbox';

export interface OpsiPenyimpananOutboxIndexedDB {
  namaBasisData?: string;
  versi?: number;
  namaToko?: string;
  indexedDB?: IDBFactory;
}

/**
 * Penyimpanan browser yang tahan reload dan mengisolasi data berdasarkan akun.
 * Berikan IDBFactory secara eksplisit pada host/test; default memakai global browser.
 */
export class PenyimpananOutboxIndexedDB implements PenyimpananPesanTertundaWebSocket {
  private readonly factory: IDBFactory;
  private readonly namaBasisData: string;
  private readonly versi: number;
  private readonly namaToko: string;
  private basisData?: Promise<IDBDatabase>;

  constructor(opsi: OpsiPenyimpananOutboxIndexedDB = {}) {
    const factory = opsi.indexedDB ?? globalThis.indexedDB;
    if (!factory || typeof factory.open !== 'function') {
      throw new Error('IndexedDB tidak tersedia pada host ini.');
    }
    this.factory = factory;
    this.namaBasisData = opsi.namaBasisData ?? 'nusantara-realtime';
    this.versi = opsi.versi ?? 1;
    this.namaToko = opsi.namaToko ?? 'websocket-outbox';
    if (!this.namaBasisData.trim() || !this.namaToko.trim() ||
        !Number.isSafeInteger(this.versi) || this.versi < 1) {
      throw new TypeError('Konfigurasi basis data outbox IndexedDB tidak valid.');
    }
  }

  public async simpan(pesan: PesanTertundaWebSocket): Promise<void> {
    this.validasiPesan(pesan);
    const db = await this.buka();
    await this.transaksi(db, 'readwrite', store => store.put({ ...pesan }));
  }

  public async daftar(identitasPengguna: string): Promise<PesanTertundaWebSocket[]> {
    this.validasiIdentitas(identitasPengguna);
    const db = await this.buka();
    const hasil = await this.transaksi<IDBValidKey | PesanTertundaWebSocket[]>(
      db, 'readonly', store => store.index('identitasPengguna').getAll(identitasPengguna),
    );
    return (hasil as PesanTertundaWebSocket[])
      .filter(p => p.identitasPengguna === identitasPengguna)
      .sort((a, b) => a.dibuatPada - b.dibuatPada || a.idPesan.localeCompare(b.idPesan))
      .map(p => ({ ...p }));
  }

  public async hapus(identitasPengguna: string, idPesan: string): Promise<boolean> {
    this.validasiIdentitas(identitasPengguna);
    if (typeof idPesan !== 'string' || !idPesan.trim()) return false;
    const db = await this.buka();
    return this.transaksi(db, 'readwrite', store => {
      const request = store.get([identitasPengguna, idPesan]);
      return request;
    }).then(async ditemukan => {
      if (!ditemukan) return false;
      await this.transaksi(db, 'readwrite', store => store.delete([identitasPengguna, idPesan]));
      return true;
    });
  }

  /** Menutup koneksi; panggil saat host dibuang atau aplikasi dimatikan. */
  public async tutup(): Promise<void> {
    if (!this.basisData) return;
    const db = await this.basisData;
    db.close();
    this.basisData = undefined;
  }

  private buka(): Promise<IDBDatabase> {
    if (this.basisData) return this.basisData;
    this.basisData = new Promise<IDBDatabase>((resolve, reject) => {
      const request = this.factory.open(this.namaBasisData, this.versi);
      request.onupgradeneeded = () => {
        const db = request.result;
        let store: IDBObjectStore;
        if (!db.objectStoreNames.contains(this.namaToko)) {
          store = db.createObjectStore(this.namaToko, {
            keyPath: ['identitasPengguna', 'idPesan'],
          });
        } else {
          store = request.transaction!.objectStore(this.namaToko);
        }
        if (!store.indexNames.contains('identitasPengguna')) {
          store.createIndex('identitasPengguna', 'identitasPengguna', { unique: false });
        }
      };
      request.onsuccess = () => {
        const db = request.result;
        db.onversionchange = () => db.close();
        resolve(db);
      };
      request.onerror = () => reject(request.error ?? new Error('Gagal membuka IndexedDB outbox.'));
      request.onblocked = () => reject(new Error('Pembukaan IndexedDB outbox terhalang koneksi lama.'));
    }).catch(error => {
      this.basisData = undefined;
      throw error;
    });
    return this.basisData!;
  }

  private transaksi<T = unknown>(
    db: IDBDatabase,
    mode: IDBTransactionMode,
    jalankan: (store: IDBObjectStore) => IDBRequest,
  ): Promise<T> {
    return new Promise((resolve, reject) => {
      let request: IDBRequest;
      let hasil: unknown;
      let selesai = false;
      try {
        const tx = db.transaction(this.namaToko, mode);
        request = jalankan(tx.objectStore(this.namaToko));
        request.onsuccess = () => { hasil = request.result; };
        request.onerror = () => {
          if (!selesai) { selesai = true; reject(request.error ?? new Error('Operasi IndexedDB gagal.')); }
        };
        tx.oncomplete = () => {
          if (!selesai) { selesai = true; resolve(hasil as T); }
        };
        tx.onerror = () => {
          if (!selesai) { selesai = true; reject(tx.error ?? new Error('Transaksi IndexedDB gagal.')); }
        };
        tx.onabort = () => {
          if (!selesai) { selesai = true; reject(tx.error ?? new Error('Transaksi IndexedDB dibatalkan.')); }
        };
      } catch (error) {
        reject(error);
      }
    });
  }

  private validasiIdentitas(nilai: string): void {
    if (typeof nilai !== 'string' || !nilai.trim() || nilai !== nilai.trim()) {
      throw new TypeError('Identitas pengguna outbox tidak valid.');
    }
  }

  private validasiPesan(p: PesanTertundaWebSocket): void {
    if (!p || typeof p !== 'object') throw new TypeError('Pesan outbox tidak valid.');
    this.validasiIdentitas(p.identitasPengguna);
    if (typeof p.idPesan !== 'string' || !p.idPesan.trim() ||
        typeof p.acara !== 'string' || !p.acara.trim() ||
        typeof p.ruang !== 'string' || !p.ruang.trim() ||
        !Number.isFinite(p.dibuatPada) || !Number.isSafeInteger(p.percobaan) || p.percobaan < 0) {
      throw new TypeError('Kolom pesan outbox IndexedDB tidak valid.');
    }
  }
}
