/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Phase 39
 * Abstraksi Cloud Storage & Pengelola Transfer Berkas Mobile (Mobile Cloud Storage & File Transfer)
 */

import * as crypto from 'node:crypto';
import {
  HasilTransferBerkas,
  MetadataBerkasCloud,
  OpsiUnggahCloud,
} from '../types';
import { LapisanKeamananMobile } from '../security/cloud_security';
import { KonfigurasiSigV4S3, mintaS3SigV4 } from './s3_sigv4';

export interface PenyediaStorageNetral {
  readonly namaPenyedia: string;
  unggah(opsi: OpsiUnggahCloud): Promise<HasilTransferBerkas>;
  unduh(urlAtauId: string): Promise<{ sukses: boolean; data?: Buffer | string; mimeType?: string; galat?: string }>;
  hapus(urlAtauId: string): Promise<boolean>;
  dapatkanMetadata(urlAtauId: string): Promise<MetadataBerkasCloud | null>;
  daftarBerkas(folder?: string): Promise<MetadataBerkasCloud[]>;
}

/**
 * Adaptor Mock Storage untuk Pengujian Unit & Offline Simulator
 */
export class AdaptorStorageMock implements PenyediaStorageNetral {
  public readonly namaPenyedia = 'mock_local';
  private berkasPeta: Map<string, { meta: MetadataBerkasCloud; konten: string | Buffer }> = new Map();

  public async unggah(opsi: OpsiUnggahCloud): Promise<HasilTransferBerkas> {
    const namaAman = LapisanKeamananMobile.amankanNamaBerkas(opsi.namaBerkas);
    if (!namaAman) {
      return { sukses: false, galat: 'Nama berkas tidak valid atau memuat path traversal.', stempelWaktu: Date.now() };
    }

    const ukuran = typeof opsi.konten === 'string' ? Buffer.byteLength(opsi.konten, 'utf8') : opsi.konten.length;
    // Batas mobile 50 MB
    if (ukuran > 50 * 1024 * 1024) {
      return { sukses: false, galat: 'Ukuran berkas melebihi batas 50 MB.', stempelWaktu: Date.now() };
    }

    // Simulasi progres transfer jika ada callback
    if (opsi.padaProgres) {
      opsi.padaProgres(25, Math.floor(ukuran * 0.25), ukuran);
      opsi.padaProgres(75, Math.floor(ukuran * 0.75), ukuran);
      opsi.padaProgres(100, ukuran, ukuran);
    }

    let randomPart = '';
    try {
      if (typeof (crypto as any)?.randomBytes === 'function') {
        randomPart = (crypto as any).randomBytes(4).toString('hex');
      }
    } catch {
      // Abaikan jika di browser
    }
    if (!randomPart) {
      randomPart = Math.random().toString(16).substring(2, 10);
    }
    const id = `file_${Date.now()}_${randomPart}`;
    const folder = opsi.folder || 'publik';
    const mimeType = opsi.mimeType || 'application/octet-stream';
    let etag = '';
    try {
      if (typeof (crypto as any)?.createHash === 'function') {
        etag = (crypto as any).createHash('md5').update(opsi.konten).digest('hex');
      }
    } catch {
      // Abaikan jika di browser
    }
    if (!etag) {
      etag = `etag_${Date.now()}_${randomPart}`;
    }

    const meta: MetadataBerkasCloud = {
      id,
      nama: namaAman,
      ukuran,
      mimeType,
      folder,
      url: `https://storage.nusantara.internal/${folder}/${id}/${namaAman}`,
      dibuatPada: new Date().toISOString(),
      etag,
      metaKustom: opsi.metadata,
    };

    this.berkasPeta.set(id, { meta, konten: opsi.konten });

    return {
      sukses: true,
      berkas: meta,
      stempelWaktu: Date.now(),
    };
  }

  public async unduh(urlAtauId: string): Promise<{ sukses: boolean; data?: Buffer | string; mimeType?: string; galat?: string }> {
    let item = this.berkasPeta.get(urlAtauId);
    if (!item) {
      for (const val of this.berkasPeta.values()) {
        if (val.meta.url === urlAtauId) {
          item = val;
          break;
        }
      }
    }

    if (!item) {
      return { sukses: false, galat: 'Berkas tidak ditemukan di cloud storage.' };
    }

    return {
      sukses: true,
      data: item.konten,
      mimeType: item.meta.mimeType,
    };
  }

  public async hapus(urlAtauId: string): Promise<boolean> {
    if (this.berkasPeta.has(urlAtauId)) {
      return this.berkasPeta.delete(urlAtauId);
    }
    for (const [k, v] of this.berkasPeta.entries()) {
      if (v.meta.url === urlAtauId) {
        return this.berkasPeta.delete(k);
      }
    }
    return false;
  }

  public async dapatkanMetadata(urlAtauId: string): Promise<MetadataBerkasCloud | null> {
    const item = this.berkasPeta.get(urlAtauId);
    if (item) return { ...item.meta };
    for (const val of this.berkasPeta.values()) {
      if (val.meta.url === urlAtauId) {
        return { ...val.meta };
      }
    }
    return null;
  }

  public async daftarBerkas(folder?: string): Promise<MetadataBerkasCloud[]> {
    const hasil: MetadataBerkasCloud[] = [];
    for (const v of this.berkasPeta.values()) {
      if (!folder || v.meta.folder === folder) {
        hasil.push({ ...v.meta });
      }
    }
    return hasil;
  }
}

/**
 * Adaptor Kontrak S3 Compatible Storage
 */
export class AdaptorStorageS3 implements PenyediaStorageNetral {
  public readonly namaPenyedia = 's3_compatible';
  private readonly endpoint: URL;
  private readonly bucket: string;
  private readonly kredensial?: KonfigurasiSigV4S3;

  constructor(endpoint: string, bucket: string, kredensial?: KonfigurasiSigV4S3) {
    let parsed: URL;
    try { parsed = new URL(endpoint); }
    catch { throw new Error('Endpoint S3 harus berupa URL HTTPS yang valid.'); }
    if (parsed.protocol !== 'https:' || parsed.username || parsed.password || parsed.search || parsed.hash) {
      throw new Error('Endpoint S3 wajib HTTPS dan tidak boleh memuat kredensial, query, atau fragment.');
    }
    if (!/^[a-z0-9][a-z0-9.-]{1,61}[a-z0-9]$/.test(bucket) ||
      bucket.includes('..') || bucket.includes('.-') || bucket.includes('-.')) {
      throw new Error('Nama bucket S3 tidak valid.');
    }
    if (kredensial && (!kredensial.accessKeyId?.trim() || !kredensial.secretAccessKey ||
      /[\r\n]/.test(kredensial.accessKeyId) || /[\r\n]/.test(kredensial.secretAccessKey))) {
      throw new Error('Kredensial S3 tidak valid.');
    }
    if (kredensial?.sessionToken && /[\r\n]/.test(kredensial.sessionToken)) {
      throw new Error('Token sesi S3 tidak valid.');
    }
    this.endpoint = parsed;
    this.bucket = bucket;
    this.kredensial = kredensial;
  }

  private pathObjek(kunci?: string): string {
    const base = this.endpoint.pathname.replace(/\/+$/, '');
    return [base, this.bucket, ...(kunci ? kunci.split('/') : [])].filter(Boolean).join('/');
  }

  private buatUrl(kunci: string): string {
    const url = new URL(this.endpoint.toString());
    url.pathname = this.pathObjek(kunci);
    return url.toString();
  }

  private ambilKunci(urlAtauId: string): string | null {
    try {
      if (!urlAtauId || urlAtauId.startsWith('/') ||
        urlAtauId.split('/').some(seg => seg === '..' || seg === '.')) return null;
      if (urlAtauId.startsWith('https://')) {
        const url = new URL(urlAtauId);
        const prefix = this.pathObjek().replace(/\/$/, '') + '/';
        if (url.origin !== this.endpoint.origin || !url.pathname.startsWith(prefix)) return null;
        return url.pathname.slice(prefix.length).split('/').map(decodeURIComponent).join('/');
      }
      return urlAtauId;
    } catch { return null; }
  }

  private async minta(metode: 'GET' | 'PUT' | 'HEAD' | 'DELETE', kunci?: string,
    isi: Buffer = Buffer.alloc(0), mimeType?: string, query?: string): Promise<Response> {
    if (!this.kredensial) throw new Error('Kredensial S3 belum dikonfigurasi; operasi ditolak.');
    return mintaS3SigV4(this.endpoint, this.bucket, metode, kunci, isi, mimeType, this.kredensial, query);
  }

  private galat(res: Response): string {
    return `Permintaan S3 gagal (HTTP ${res.status} ${res.statusText}).`;
  }

  private metadata(kunci: string, ukuran: number, mimeType: string, etag?: string,
    dibuatPada?: string): MetadataBerkasCloud {
    return {
      id: kunci, nama: kunci.split('/').pop() || kunci, ukuran,
      mimeType: mimeType || 'application/octet-stream',
      folder: kunci.includes('/') ? kunci.slice(0, kunci.lastIndexOf('/')) : undefined,
      url: this.buatUrl(kunci), dibuatPada: dibuatPada || new Date().toISOString(),
      etag: etag?.replace(/^"|"$/g, ''),
    };
  }

  public async unggah(opsi: OpsiUnggahCloud): Promise<HasilTransferBerkas> {
    const nama = LapisanKeamananMobile.amankanNamaBerkas(opsi.namaBerkas);
    const folder = opsi.folder ? LapisanKeamananMobile.amankanNamaBerkas(opsi.folder) : '';
    if (!nama || (opsi.folder && !folder)) {
      return { sukses: false, galat: 'Nama berkas atau folder tidak valid.', stempelWaktu: Date.now() };
    }
    const isi = Buffer.isBuffer(opsi.konten) ? opsi.konten : Buffer.from(opsi.konten, 'utf8');
    if (isi.length > 50 * 1024 * 1024) {
      return { sukses: false, galat: 'Ukuran berkas melebihi batas 50 MB.', stempelWaktu: Date.now() };
    }
    const key = [folder, nama].filter(Boolean).join('/');
    try {
      const res = await this.minta('PUT', key, isi, opsi.mimeType || 'application/octet-stream');
      if (!res.ok) return { sukses: false, galat: this.galat(res), stempelWaktu: Date.now() };
      opsi.padaProgres?.(100, isi.length, isi.length);
      return { sukses: true, berkas: this.metadata(key, isi.length,
        opsi.mimeType || 'application/octet-stream', res.headers.get('etag') || undefined), stempelWaktu: Date.now() };
    } catch (err) {
      return { sukses: false, galat: err instanceof Error ? err.message : 'Unggah S3 gagal.', stempelWaktu: Date.now() };
    }
  }

  public async unduh(urlAtauId: string): Promise<{ sukses: boolean; data?: Buffer | string; mimeType?: string; galat?: string }> {
    const key = this.ambilKunci(urlAtauId);
    if (!key) return { sukses: false, galat: 'Kunci berkas S3 tidak valid.' };
    try {
      const res = await this.minta('GET', key);
      if (!res.ok) return { sukses: false, galat: this.galat(res) };
      return { sukses: true, data: Buffer.from(await res.arrayBuffer()),
        mimeType: res.headers.get('content-type') || 'application/octet-stream' };
    } catch (err) { return { sukses: false, galat: err instanceof Error ? err.message : 'Unduhan S3 gagal.' }; }
  }

  public async hapus(urlAtauId: string): Promise<boolean> {
    const key = this.ambilKunci(urlAtauId);
    if (!key) return false;
    try { return (await this.minta('DELETE', key)).ok; } catch { return false; }
  }

  public async dapatkanMetadata(urlAtauId: string): Promise<MetadataBerkasCloud | null> {
    const key = this.ambilKunci(urlAtauId);
    if (!key) return null;
    try {
      const res = await this.minta('HEAD', key);
      if (!res.ok) return null;
      const size = Number(res.headers.get('content-length') || 0);
      return this.metadata(key, Number.isFinite(size) ? size : 0,
        res.headers.get('content-type') || 'application/octet-stream',
        res.headers.get('etag') || undefined, res.headers.get('last-modified') || undefined);
    } catch { return null; }
  }

  public async daftarBerkas(folder?: string): Promise<MetadataBerkasCloud[]> {
    const prefix = folder ? LapisanKeamananMobile.amankanNamaBerkas(folder) : '';
    if (folder && !prefix) throw new Error('Folder S3 tidak valid.');
    const params = new URLSearchParams({ 'list-type': '2' });
    if (prefix) params.set('prefix', prefix + '/');
    const res = await this.minta('GET', undefined, Buffer.alloc(0), undefined, params.toString());
    if (!res.ok) throw new Error(this.galat(res));
    const xml = await res.text();
    const hasil: MetadataBerkasCloud[] = [];
    const decode = (value: string) => value.replace(/&amp;/g, '&').replace(/&lt;/g, '<')
      .replace(/&gt;/g, '>').replace(/&quot;/g, '"').replace(/&apos;/g, "'");
    for (const blok of xml.match(/<Contents>[\s\S]*?<\/Contents>/g) || []) {
      const ambil = (tag: string) => decode(blok.match(new RegExp(`<${tag}>([\\s\\S]*?)<\\/${tag}>`))?.[1] || '');
      const key = ambil('Key');
      if (!key || key.split('/').some(seg => seg === '..' || seg === '.')) continue;
      const size = Number(ambil('Size'));
      hasil.push(this.metadata(key, Number.isFinite(size) ? size : 0,
        'application/octet-stream', ambil('ETag'), ambil('LastModified')));
    }
    return hasil;
  }
}

/**
 * Pengelola Utama Transfer Berkas Mobile (Mobile File Transfer Manager)
 */
export class PengelolaTransferBerkasMobile {
  private static instance: PengelolaTransferBerkasMobile;
  private penyediaAktif: PenyediaStorageNetral = new AdaptorStorageMock();
  private cacheSinkron: Map<string, { meta: MetadataBerkasCloud; konten: string | Buffer }> = new Map();

  public static dapatkanInstance(): PengelolaTransferBerkasMobile {
    if (!this.instance) {
      this.instance = new PengelolaTransferBerkasMobile();
    }
    return this.instance;
  }

  public pasangPenyedia(penyedia: PenyediaStorageNetral): void {
    this.penyediaAktif = penyedia;
  }

  public dapatkanPenyedia(): PenyediaStorageNetral {
    return this.penyediaAktif;
  }

  public unggah(opsi: OpsiUnggahCloud): Promise<HasilTransferBerkas> {
    return this.penyediaAktif.unggah(opsi);
  }

  public unggahSinkron(namaBerkas: string, konten: string | Buffer, folder = 'publik'): HasilTransferBerkas {
    const namaAman = LapisanKeamananMobile.amankanNamaBerkas(namaBerkas);
    if (!namaAman) {
      return { sukses: false, galat: 'Nama berkas tidak valid atau memuat path traversal.', stempelWaktu: Date.now() };
    }
    const ukuran = typeof konten === 'string' ? Buffer.byteLength(konten, 'utf8') : konten.length;
    if (ukuran > 50 * 1024 * 1024) {
      return { sukses: false, galat: 'Ukuran berkas melebihi batas 50 MB.', stempelWaktu: Date.now() };
    }
    const folderAman = LapisanKeamananMobile.amankanNamaBerkas(folder) || 'publik';
    const id = `file_${Date.now()}`;
    const meta: MetadataBerkasCloud = {
      id,
      nama: namaAman,
      ukuran,
      mimeType: namaAman.endsWith('.csv') ? 'text/csv' : 'text/plain',
      folder: folderAman,
      url: `https://storage.nusantara.internal/${folderAman}/${id}/${namaAman}`,
      dibuatPada: new Date().toISOString(),
    };
    this.cacheSinkron.set(id, { meta, konten });
    return {
      sukses: true,
      berkas: meta,
      stempelWaktu: Date.now(),
    };
  }

  public unduhSinkron(urlAtauId: string): { sukses: boolean; data?: Buffer | string; mimeType?: string; galat?: string } {
    const item = this.cacheSinkron.get(urlAtauId);
    if (item) {
      return { sukses: true, data: item.konten, mimeType: item.meta.mimeType };
    }
    for (const val of this.cacheSinkron.values()) {
      if (val.meta.url === urlAtauId) {
        return { sukses: true, data: val.konten, mimeType: val.meta.mimeType };
      }
    }
    return { sukses: false, galat: `Berkas '${urlAtauId}' tidak ditemukan.` };
  }

  public unduh(urlAtauId: string) {
    return this.penyediaAktif.unduh(urlAtauId);
  }

  public hapus(urlAtauId: string): Promise<boolean> {
    return this.penyediaAktif.hapus(urlAtauId);
  }

  public daftarBerkas(folder?: string): Promise<MetadataBerkasCloud[]> {
    return this.penyediaAktif.daftarBerkas(folder);
  }
}
