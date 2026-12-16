/**
 * Fase 347 — penyimpanan arsip audit native POSIX.
 * Windows sengaja fail-closed sampai adapter ACL NTFS khusus tersedia.
 */
import { constants as c } from 'node:fs';
import { link, lstat, mkdir, open, readdir, rename, unlink } from 'node:fs/promises';
import { dirname, isAbsolute, join, resolve, sep } from 'node:path';
import { randomUUID } from 'node:crypto';

const NAMA_ARSIP = /^audit-[a-f0-9]{24}\.nas-archive\.json$/;
const BATAS_BERKAS = 8 * 1024 * 1024 + 16_384;

function pastikanPOSIX(): void {
  if ((process.platform !== 'linux' && process.platform !== 'darwin') || typeof process.getuid !== 'function') {
    throw new Error('Penyimpanan arsip audit native saat ini hanya mendukung Linux/macOS; Windows memerlukan adapter ACL NTFS.');
  }
}
function uid(): number { return process.getuid!(); }
function absolut(jalur: string): string {
  if (!isAbsolute(jalur) || jalur.includes('\0') || jalur.length > 1024) throw new Error('Jalur arsip audit harus absolut dan valid.');
  return resolve(jalur);
}
async function tanpaSymlink(jalur: string): Promise<void> {
  const p = absolut(jalur);
  let current: string = sep;
  for (const part of p.split(sep).filter(Boolean)) {
    current = current === sep ? sep + part : current + sep + part;
    const info = await lstat(current);
    if (info.isSymbolicLink()) throw new Error('Direktori arsip menolak symbolic link.');
  }
}
async function direktoriAman(dir: string, buat = false): Promise<void> {
  pastikanPOSIX();
  const p = absolut(dir);
  if (buat) await mkdir(p, { recursive: true, mode: 0o700 });
  await tanpaSymlink(p);
  const info = await lstat(p);
  if (!info.isDirectory() || info.uid !== uid() || (info.mode & 0o077) !== 0) {
    throw new Error('Direktori arsip harus dimiliki host dan memiliki izin maksimal 0700.');
  }
}
async function fsyncDirektori(dir: string): Promise<void> {
  const h = await open(dir, c.O_RDONLY);
  try { await h.sync(); } finally { await h.close(); }
}
async function tulisTemp(dir: string, isi: string): Promise<string> {
  const tmp = join(dir, '.audit-tmp-' + randomUUID());
  const h = await open(tmp, c.O_WRONLY | c.O_CREAT | c.O_EXCL | (c.O_NOFOLLOW ?? 0), 0o600);
  try { await h.writeFile(isi, 'utf8'); await h.sync(); } finally { await h.close(); }
  return tmp;
}
async function bacaAman(jalur: string): Promise<string> {
  const p = absolut(jalur);
  await tanpaSymlink(p);
  const h = await open(p, c.O_RDONLY | (c.O_NOFOLLOW ?? 0));
  try {
    const s = await h.stat();
    if (!s.isFile() || s.uid !== uid() || (s.mode & 0o077) !== 0 || s.size > BATAS_BERKAS) {
      throw new Error('Arsip audit harus berupa file privat 0600 dengan ukuran terbatas.');
    }
    return await h.readFile({ encoding: 'utf8' });
  } finally { await h.close(); }
}

export function buatPenyimpananArsipAuditNASNode(direktoriArsip: string) {
  pastikanPOSIX();
  const dir = absolut(direktoriArsip);
  return {
    direktori: dir,
    async siapkan(): Promise<void> { await direktoriAman(dir, true); },
    async simpanArsipAtomik(nama: string, isi: string): Promise<string> {
      if (!NAMA_ARSIP.test(nama) || Buffer.byteLength(isi, 'utf8') > BATAS_BERKAS) throw new Error('Nama atau ukuran arsip audit tidak valid.');
      await direktoriAman(dir, true);
      const target = join(dir, nama);
      const tmp = await tulisTemp(dir, isi);
      try {
        try { await link(tmp, target); }
        catch (error) {
          if (!(error && typeof error === 'object' && 'code' in error && error.code === 'EEXIST')) throw error;
          const lama = await bacaAman(target);
          if (lama !== isi) throw new Error('Nama arsip sudah dipakai oleh isi yang berbeda.');
        }
        await fsyncDirektori(dir);
      } finally { await unlink(tmp).catch(() => undefined); }
      return await bacaAman(target);
    },
    async bacaArsip(nama: string): Promise<string> {
      if (!NAMA_ARSIP.test(nama)) throw new Error('Nama arsip tidak valid.');
      await direktoriAman(dir);
      return bacaAman(join(dir, nama));
    },
    /**
     * Ekspor salinan arsip ke jalur yang dipilih dialog native host.
     * File baru dibuat eksklusif dengan mode 0600; file tujuan yang sudah ada ditolak.
     */
    async eksporArsipKeJalur(nama: string, tujuan: string, isi: string): Promise<{ jalur: string; ukuranByte: number }> {
      if (!NAMA_ARSIP.test(nama) || Buffer.byteLength(isi, 'utf8') > BATAS_BERKAS) throw new Error('Nama atau ukuran ekspor tidak valid.');
      const target = absolut(tujuan);
      if (target.split(sep).pop() !== nama) throw new Error('Nama file tujuan ekspor tidak cocok dengan arsip.');
      const parent = dirname(target);
      await tanpaSymlink(parent);
      const dirInfo = await lstat(parent);
      if (!dirInfo.isDirectory() || dirInfo.uid !== uid()) throw new Error('Folder tujuan ekspor harus berupa direktori milik pengguna host.');
      const handle = await open(target, c.O_WRONLY | c.O_CREAT | c.O_EXCL | (c.O_NOFOLLOW ?? 0), 0o600);
      try {
        await handle.writeFile(isi, 'utf8');
        await handle.sync();
        const info = await handle.stat();
        if (!info.isFile() || info.uid !== uid() || (info.mode & 0o077) !== 0 || info.size !== Buffer.byteLength(isi, 'utf8')) {
          throw new Error('File hasil ekspor tidak memenuhi pemeriksaan keamanan.');
        }
      } catch (error) {
        await handle.close().catch(() => undefined);
        await unlink(target).catch(() => undefined);
        throw error;
      }
      await handle.close();
      await fsyncDirektori(parent);
      const hasil = await bacaAman(target);
      if (hasil !== isi) { await unlink(target).catch(() => undefined); throw new Error('Verifikasi hasil ekspor tidak cocok.'); }
      return { jalur: target, ukuranByte: Buffer.byteLength(hasil, 'utf8') };
    },
    async hapusArsip(nama: string): Promise<void> {
      if (!NAMA_ARSIP.test(nama)) throw new Error('Nama arsip tidak valid.');
      await direktoriAman(dir);
      const target = join(dir, nama);
      await bacaAman(target);
      const info = await lstat(target);
      if (!info.isFile() || info.isSymbolicLink() || info.uid !== uid() || (info.mode & 0o077) !== 0) {
        throw new Error('Penghapusan arsip menolak file yang tidak aman.');
      }
      await unlink(target);
      await fsyncDirektori(dir);
    },
    async daftarArsip(): Promise<Array<{ nama: string; ukuranByte: number; diubahPada: string }>> {
      await direktoriAman(dir, true);
      const nama = (await readdir(dir)).filter(n => NAMA_ARSIP.test(n)).sort().reverse();
      if (nama.length > 200) throw new Error('Jumlah arsip melampaui batas pemeriksaan aman; retensi dibatalkan.');
      const hasil = [];
      for (const file of nama) {
        const path = join(dir, file);
        await tanpaSymlink(path);
        const info = await lstat(path);
        if (!info.isFile() || info.uid !== uid() || (info.mode & 0o077) !== 0 || info.size > BATAS_BERKAS) {
          throw new Error('Arsip ditemukan dengan tipe, pemilik, atau izin yang tidak aman.');
        }
        hasil.push({ nama: file, ukuranByte: info.size, diubahPada: info.mtime.toISOString() });
      }
      return hasil;
    },
    async kosongkanJurnalAtomik(jalurJurnal: string): Promise<void> {
      const jurnal = absolut(jalurJurnal);
      const parent = dirname(jurnal);
      await direktoriAman(parent);
      const infoJurnal = await lstat(jurnal);
      if (!infoJurnal.isFile() || infoJurnal.isSymbolicLink() || infoJurnal.uid !== uid() || (infoJurnal.mode & 0o077) !== 0) {
        throw new Error('Jurnal aktif harus berupa file privat yang dimiliki host sebelum rotasi.');
      }
      const tmp = await tulisTemp(parent, '');
      try { await rename(tmp, jurnal); await fsyncDirektori(parent); }
      finally { await unlink(tmp).catch(() => undefined); }
    },
    async pulihkanJurnalAtomik(jalurJurnal: string, isi: string): Promise<void> {
      const jurnal = absolut(jalurJurnal);
      const parent = dirname(jurnal);
      await direktoriAman(parent);
      try {
        const existing = await lstat(jurnal);
        if (!existing.isFile() || existing.isSymbolicLink() || existing.uid !== uid() ||
            (existing.mode & 0o077) !== 0 || existing.size !== 0) {
          throw new Error('Pemulihan hanya diizinkan jika jurnal aktif kosong dan aman.');
        }
      } catch (error) {
        if (!(error && typeof error === 'object' && 'code' in error && error.code === 'ENOENT')) throw error;
      }
      const tmp = await tulisTemp(parent, isi);
      try { await rename(tmp, jurnal); await fsyncDirektori(parent); }
      finally { await unlink(tmp).catch(() => undefined); }
    },
  };
}
