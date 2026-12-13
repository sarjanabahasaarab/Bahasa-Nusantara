/**
 * Fase 345 — adapter filesystem POSIX untuk jurnal audit NAS.
 *
 * Hanya berjalan pada Linux/macOS. Semua komponen jalur diperiksa agar bukan
 * symlink; direktori jurnal harus dimiliki proses host dan bermode privat,
 * berkas jurnal harus reguler, dimiliki proses host, dan tidak dapat dibaca
 * grup/publik. Pada Windows gunakan adapter native yang memeriksa ACL NTFS.
 */
import { constants as fsConstants } from 'node:fs';
import { lstat, mkdir, open } from 'node:fs/promises';
import { dirname, isAbsolute, resolve, sep } from 'node:path';
import type { FSJurnalAuditNAS, OpsiPencatatAuditNAS } from './audit-paket-nas';

function pastikanPOSIX(): void {
  if (process.platform !== 'linux' && process.platform !== 'darwin') {
    throw new Error('Adapter audit POSIX hanya tersedia di Linux/macOS; Windows memerlukan pemeriksaan ACL NTFS native.');
  }
  if (typeof process.getuid !== 'function') {
    throw new Error('Host tidak menyediakan identitas pemilik proses untuk pemeriksaan jurnal audit.');
  }
}

function uidHost(): number {\n  const ambilUid = process.getuid;\n  if (typeof ambilUid !== 'function') throw new Error('Host tidak menyediakan UID proses.');\n  return ambilUid();\n}\n\nfunction jalurAbsolut(jalur: string): string {
  if (!isAbsolute(jalur) || jalur.includes('\0')) {
    throw new Error('Jalur audit native harus absolut dan valid.');
  }
  return resolve(jalur);
}

async function periksaKomponenTanpaSymlink(jalur: string): Promise<void> {
  const absolut = jalurAbsolut(jalur);
  const bagian = absolut.split(sep).filter(Boolean);
  let saatIni: string = sep;
  for (const nama of bagian) {
    saatIni = saatIni === sep ? sep + nama : saatIni + sep + nama;
    const info = await lstat(saatIni);
    if (info.isSymbolicLink()) throw new Error('Jalur audit menolak komponen symbolic link.');
  }
}

async function periksaDirektoriAman(jalur: string): Promise<void> {
  pastikanPOSIX();
  const direktori = jalurAbsolut(jalur);
  await periksaKomponenTanpaSymlink(direktori);
  const info = await lstat(direktori);
  if (!info.isDirectory() || info.uid !== uidHost() || (info.mode & 0o077) !== 0) {
    throw new Error('Direktori audit harus dimiliki proses host dan memiliki izin maksimal 0700.');
  }
}

async function periksaBerkasAman(jalur: string): Promise<void> {
  pastikanPOSIX();
  const berkas = jalurAbsolut(jalur);
  await periksaKomponenTanpaSymlink(berkas);
  const info = await lstat(berkas);
  if (!info.isFile() || info.isSymbolicLink() || info.uid !== uidHost() || (info.mode & 0o077) !== 0) {
    throw new Error('Berkas audit harus reguler, dimiliki proses host, dan memiliki izin maksimal 0600.');
  }
}

const fsAman: FSJurnalAuditNAS = {
  async mkdir(jalur, opsi) {
    pastikanPOSIX();
    const direktori = jalurAbsolut(jalur);
    await mkdir(direktori, { recursive: opsi.recursive, mode: 0o700 });
    await periksaDirektoriAman(direktori);
  },
  async readFile(jalur, encoding) {
    const berkas = jalurAbsolut(jalur);
    await periksaBerkasAman(berkas);
    const handle = await open(berkas, fsConstants.O_RDONLY | (fsConstants.O_NOFOLLOW ?? 0));
    try {
      const info = await handle.stat();
      if (!info.isFile() || info.uid !== uidHost() || (info.mode & 0o077) !== 0) {
        throw new Error('Berkas audit berubah atau izin berkas tidak aman.');
      }
      return await handle.readFile({ encoding });
    } finally {
      await handle.close();
    }
  },
  async appendFile(jalur, isi, opsi) {
    const berkas = jalurAbsolut(jalur);
    await periksaDirektoriAman(dirname(berkas));
    const noFollow = fsConstants.O_NOFOLLOW ?? 0;
    const handle = await open(
      berkas,
      fsConstants.O_WRONLY | fsConstants.O_APPEND | fsConstants.O_CREAT | noFollow,
      0o600,
    );
    try {
      const info = await handle.stat();
      if (!info.isFile() || info.uid !== uidHost() || (info.mode & 0o077) !== 0) {
        throw new Error('Berkas audit tidak memenuhi izin privat 0600.');
      }
      await handle.writeFile(isi, { encoding: opsi.encoding });
      await handle.sync();
    } finally {
      await handle.close();
    }
  },
};

export interface OpsiPenyimpananAuditNASNode extends OpsiPencatatAuditNAS {
  periksaKeamanan(): Promise<{ aman: boolean; platform: string; alasan: string[] }>;
}

export function buatPenyimpananAuditNASNode(jalurBerkas: string): OpsiPenyimpananAuditNASNode {
  pastikanPOSIX();
  const berkas = jalurAbsolut(jalurBerkas);
  if (berkas === sep || berkas.length > 1024) throw new Error('Jalur berkas audit native tidak valid.');
  return {
    fs: fsAman,
    jalurBerkas: berkas,
    async periksaKeamanan() {
      const alasan: string[] = [];
      try {
        await periksaDirektoriAman(dirname(berkas));
        try { await periksaBerkasAman(berkas); }
        catch (error) {
          if (!(error && typeof error === 'object' && 'code' in error && error.code === 'ENOENT')) throw error;
        }
      } catch (error) {
        alasan.push(error instanceof Error ? error.message : 'Pemeriksaan keamanan jurnal gagal.');
      }
      return { aman: alasan.length === 0, platform: process.platform, alasan };
    },
  };
}
