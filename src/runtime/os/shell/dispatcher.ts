/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Dispatcher shell NUSANTARA yang memakai VFS terpasang.
 * Semua akses filesystem melewati kebijakan otorisasi dari pemanggil.
 * Bukan pengganti syscall atau boundary keamanan kernel.
 */
import type { DirectoryEntry, FileMetadata } from '../filesystem/types.js';
import { VirtualFileSystem } from '../filesystem/vfs.js';
import type { ParsedShellCommand } from './command-parser.js';
import { daftarPerintahShell } from './command-parser.js';
import type { ProcessManager } from '../process/manager.js';
import type { ProcessCapability } from '../security/process-capabilities.js';

export function buatPemeriksaIzinShellDariProses(
  processManager: ProcessManager,
  pid: number,
): (operasi: ShellOperation, jalur: string) => boolean {
  const kapabilitas: Record<ShellOperation, ProcessCapability> = {
    baca: 'filesystem.read',
    telusuri: 'filesystem.traverse',
    buat: 'filesystem.create',
    hapus: 'filesystem.delete',
    'salin-sumber': 'filesystem.read',
    'salin-tujuan': 'filesystem.copy',
    'pindah-sumber': 'filesystem.move',
    'pindah-tujuan': 'filesystem.move',
    matikan: 'system.power',
    'mulai-ulang': 'system.power',
    'lihat-sistem': 'system.inspect',
    'lihat-proses': 'process.inspect',
    'lihat-memori': 'memory.inspect',
    'lihat-jaringan': 'network.inspect',
  };
  return (operasi, jalur) => processManager.has_capability(pid, kapabilitas[operasi], jalur);
}

export type ShellOperation =
  | 'baca'
  | 'telusuri'
  | 'buat'
  | 'hapus'
  | 'salin-sumber'
  | 'salin-tujuan'
  | 'pindah-sumber'
  | 'pindah-tujuan'
  | 'matikan'
  | 'mulai-ulang'
  | 'lihat-sistem'
  | 'lihat-proses'
  | 'lihat-memori'
  | 'lihat-jaringan';

export interface ShellSession {
  direktoriKerja: string;
}

export interface ShellDispatcherOptions {
  readonly vfs: VirtualFileSystem;
  readonly izinkan: (operasi: ShellOperation, jalur: string) => boolean;
  readonly konfirmasi: (perintah: ParsedShellCommand, jalur: string) => boolean;
  readonly batasCari?: number;
  readonly batasKedalamanCari?: number;
  readonly batasSalinByte?: number;
  readonly infoSistem?: () => string;
  readonly statusSistem?: () => string;
  readonly daftarProses?: () => string;
  readonly infoMemori?: () => string;
  readonly infoJaringan?: () => string;
  readonly matikan?: () => string;
  readonly mulaiUlang?: () => string;
  readonly bersihkan?: () => string;
}

export interface ShellExecutionResult {
  readonly ok: boolean;
  readonly output: string;
  readonly code:
    | 'OK'
    | 'TIDAK_DIIJINKAN'
    | 'TIDAK_DITEMUKAN'
    | 'JENIS_TIDAK_SESUAI'
    | 'SUDAH_ADA'
    | 'KONFIRMASI_DITOLAK'
    | 'BATAS_TERLAMPAUI'
    | 'LAYANAN_TIDAK_TERSEDIA'
    | 'GAGAL';
}

const sukses = (output: string): ShellExecutionResult => ({ ok: true, output, code: 'OK' });
const gagal = (code: ShellExecutionResult['code'], output: string): ShellExecutionResult => ({ ok: false, output, code });

export function buatSesiShell(direktoriAwal = '/'): ShellSession {
  return { direktoriKerja: normalisasiJalur('/', direktoriAwal) };
}

export function normalisasiJalur(direktoriKerja: string, masukan: string): string {
  const gabungan = masukan.startsWith('/')
    ? masukan
    : (direktoriKerja === '/' ? '/' + masukan : direktoriKerja + '/' + masukan);
  const bagian: string[] = [];
  for (const segmen of gabungan.split('/')) {
    if (!segmen || segmen === '.') continue;
    if (segmen === '..') bagian.pop();
    else bagian.push(segmen);
  }
  return '/' + bagian.join('/');
}

function formatEntri(entri: DirectoryEntry): string {
  const penanda = entri.type === 'directory' ? '[DIR]' : entri.type === 'character_device' ? '[DEV]' : '[FILE]';
  return penanda + ' ' + entri.name + (entri.type === 'regular' ? ' (' + entri.size + ' byte)' : '');
}

function layananTidakTersedia(nama: string): ShellExecutionResult {
  return gagal('LAYANAN_TIDAK_TERSEDIA', 'Layanan "' + nama + '" belum dihubungkan ke kernel/runtime.');
}

function izin(options: ShellDispatcherOptions, operasi: ShellOperation, jalur: string): boolean {
  try {
    return options.izinkan(operasi, jalur) === true;
  } catch {
    return false;
  }
}

function konfirmasi(options: ShellDispatcherOptions, perintah: ParsedShellCommand, jalur: string): boolean {
  try {
    return options.konfirmasi(perintah, jalur) === true;
  } catch {
    return false;
  }
}

export function jalankanPerintahShell(
  perintah: ParsedShellCommand,
  sesi: ShellSession,
  options: ShellDispatcherOptions,
): ShellExecutionResult {
  const { command, args } = perintah;
  const vfs = options.vfs;

  switch (command.id) {
    case 'bantuan': {
      const daftar = daftarPerintahShell()
        .filter((item) => !args[0] || item.nama.includes(args[0]) || item.description.toLocaleLowerCase('id-ID').includes(args[0].toLocaleLowerCase('id-ID')))
        .map((item) => item.nama + ' — ' + item.description);
      return sukses(daftar.length ? daftar.join('\n') : 'Tidak ada perintah yang cocok.');
    }
    case 'lokasi':
      return sukses(sesi.direktoriKerja);
    case 'daftar-berkas': {
      const jalur = normalisasiJalur(sesi.direktoriKerja, args[0] ?? '.');
      if (!izin(options, 'baca', jalur) || !izin(options, 'telusuri', jalur)) return gagal('TIDAK_DIIJINKAN', 'Akses direktori ditolak: ' + jalur);
      const entri = vfs.readdir(jalur);
      if (!entri) return gagal('TIDAK_DITEMUKAN', 'Direktori tidak ditemukan atau bukan direktori: ' + jalur);
      return sukses(entri.length ? entri.map(formatEntri).join('\n') : '(direktori kosong)');
    }
    case 'masuk': {
      const jalur = normalisasiJalur(sesi.direktoriKerja, args[0]);
      if (!izin(options, 'telusuri', jalur)) return gagal('TIDAK_DIIJINKAN', 'Izin memasuki direktori ditolak: ' + jalur);
      const meta = vfs.stat(jalur);
      if (!meta) return gagal('TIDAK_DITEMUKAN', 'Direktori tidak ditemukan: ' + jalur);
      if (meta.type !== 'directory') return gagal('JENIS_TIDAK_SESUAI', 'Tujuan bukan direktori: ' + jalur);
      sesi.direktoriKerja = jalur;
      return sukses('Direktori kerja: ' + jalur);
    }
    case 'buat-folder': {
      const jalur = normalisasiJalur(sesi.direktoriKerja, args[0]);
      if (!izin(options, 'buat', jalur)) return gagal('TIDAK_DIIJINKAN', 'Izin membuat direktori ditolak: ' + jalur);
      if (vfs.stat(jalur)) return gagal('SUDAH_ADA', 'Tujuan sudah ada: ' + jalur);
      return vfs.mkdir(jalur)
        ? sukses('Direktori dibuat: ' + jalur)
        : gagal('GAGAL', 'Gagal membuat direktori. Pastikan direktori induk tersedia.');
    }
    case 'hapus-berkas': {
      const jalur = normalisasiJalur(sesi.direktoriKerja, args[0]);
      if (!izin(options, 'hapus', jalur)) return gagal('TIDAK_DIIJINKAN', 'Izin menghapus ditolak: ' + jalur);
      const meta = vfs.stat(jalur);
      if (!meta) return gagal('TIDAK_DITEMUKAN', 'Berkas tidak ditemukan: ' + jalur);
      if (meta.type !== 'regular') return gagal('JENIS_TIDAK_SESUAI', 'Perintah ini hanya menghapus berkas biasa.');
      if (!konfirmasi(options, perintah, jalur)) return gagal('KONFIRMASI_DITOLAK', 'Penghapusan dibatalkan.');
      return vfs.unlink(jalur) ? sukses('Berkas dihapus: ' + jalur) : gagal('GAGAL', 'Gagal menghapus berkas.');
    }
    case 'salin': {
      const sumber = normalisasiJalur(sesi.direktoriKerja, args[0]);
      const tujuan = normalisasiJalur(sesi.direktoriKerja, args[1]);
      if (!izin(options, 'salin-sumber', sumber) || !izin(options, 'salin-tujuan', tujuan)) {
        return gagal('TIDAK_DIIJINKAN', 'Izin membaca sumber atau membuat tujuan ditolak.');
      }
      const meta = vfs.stat(sumber);
      if (!meta) return gagal('TIDAK_DITEMUKAN', 'Sumber tidak ditemukan: ' + sumber);
      if (meta.type !== 'regular') return gagal('JENIS_TIDAK_SESUAI', 'Hanya berkas biasa yang dapat disalin.');
      if (vfs.stat(tujuan)) return gagal('SUDAH_ADA', 'Tujuan sudah ada; penimpaan tidak diizinkan: ' + tujuan);
      const batas = options.batasSalinByte ?? 1024 * 1024;
      if (meta.size > batas) return gagal('BATAS_TERLAMPAUI', 'Berkas melebihi batas salin ' + batas + ' byte.');
      const induk = tujuan.slice(0, tujuan.lastIndexOf('/')) || '/';
      const metaInduk = vfs.stat(induk);
      if (!metaInduk || metaInduk.type !== 'directory') return gagal('TIDAK_DITEMUKAN', 'Direktori tujuan tidak ditemukan: ' + induk);
      const sumberTerurai = vfs.resolve(sumber);
      const tujuanTerurai = vfs.resolve(tujuan);
      if (!sumberTerurai || !tujuanTerurai) return gagal('TIDAK_DITEMUKAN', 'Sumber atau tujuan tidak berada pada filesystem terpasang.');
      const data = sumberTerurai.fs.read(sumberTerurai.relPath, 0, meta.size);
      if (!data || data.byteLength !== meta.size) return gagal('GAGAL', 'Tidak dapat membaca seluruh isi sumber.');
      // create() menolak tujuan yang sudah ada secara langsung pada filesystem.
      if (!tujuanTerurai.fs.create(tujuanTerurai.relPath, 'regular')) return gagal('SUDAH_ADA', 'Tujuan sudah ada atau tidak dapat dibuat: ' + tujuan);
      const tertulis = tujuanTerurai.fs.write(tujuanTerurai.relPath, 0, data);
      if (tertulis !== data.byteLength) {
        tujuanTerurai.fs.remove(tujuanTerurai.relPath);
        return gagal('GAGAL', 'Penyalinan tidak lengkap; berkas parsial dibersihkan.');
      }
      return sukses('Berkas disalin: ' + sumber + ' → ' + tujuan);
    }
    case 'cari': {
      const kata = args[0].toLocaleLowerCase('id-ID');
      const akar = normalisasiJalur(sesi.direktoriKerja, args[1] ?? '.');
      const batas = options.batasCari ?? 1000;
      const batasDalam = options.batasKedalamanCari ?? 16;
      const hasil: string[] = [];
      const tumpukan: Array<{ jalur: string; dalam: number }> = [{ jalur: akar, dalam: 0 }];
      let diperiksa = 0;
      while (tumpukan.length && diperiksa < batas) {
        const saat = tumpukan.pop()!;
        if (!izin(options, 'baca', saat.jalur) || !izin(options, 'telusuri', saat.jalur)) continue;
        const entri = vfs.readdir(saat.jalur);
        if (!entri) continue;
        for (const item of entri) {
          diperiksa += 1;
          const jalur = normalisasiJalur(saat.jalur, item.name);
          if (item.name.toLocaleLowerCase('id-ID').includes(kata)) hasil.push(jalur);
          if (item.type === 'directory' && saat.dalam < batasDalam && diperiksa < batas) {
            tumpukan.push({ jalur, dalam: saat.dalam + 1 });
          }
          if (diperiksa >= batas) break;
        }
      }
      if (tumpukan.length || diperiksa >= batas) return gagal('BATAS_TERLAMPAUI', hasil.length ? hasil.join('\n') + '\nPencarian dihentikan pada batas aman.' : 'Pencarian mencapai batas aman tanpa hasil.');
      return sukses(hasil.length ? hasil.join('\n') : 'Tidak ditemukan: ' + args[0]);
    }
    case 'info-sistem':
      if (!izin(options, 'lihat-sistem', '/')) return gagal('TIDAK_DIIJINKAN', 'Izin melihat informasi sistem ditolak.');
      return options.infoSistem ? sukses(options.infoSistem()) : layananTidakTersedia('info sistem');
    case 'status':
      if (!izin(options, 'lihat-sistem', '/')) return gagal('TIDAK_DIIJINKAN', 'Izin melihat status sistem ditolak.');
      return options.statusSistem ? sukses(options.statusSistem()) : layananTidakTersedia('status sistem');
    case 'daftar-proses':
      if (!izin(options, 'lihat-proses', '/')) return gagal('TIDAK_DIIJINKAN', 'Izin melihat daftar proses ditolak.');
      return options.daftarProses ? sukses(options.daftarProses()) : layananTidakTersedia('daftar proses');
    case 'info-memori':
      if (!izin(options, 'lihat-memori', '/')) return gagal('TIDAK_DIIJINKAN', 'Izin melihat informasi memori ditolak.');
      return options.infoMemori ? sukses(options.infoMemori()) : layananTidakTersedia('info memori');
    case 'info-jaringan':
      if (!izin(options, 'lihat-jaringan', '/')) return gagal('TIDAK_DIIJINKAN', 'Izin melihat informasi jaringan ditolak.');
      return options.infoJaringan ? sukses(options.infoJaringan()) : layananTidakTersedia('info jaringan');
    case 'bersihkan':
      return options.bersihkan ? sukses(options.bersihkan()) : sukses('[BERSIHKAN_TAMPILAN]');
    case 'pindah': {
      const sumber = normalisasiJalur(sesi.direktoriKerja, args[0]);
      const tujuan = normalisasiJalur(sesi.direktoriKerja, args[1]);
      if (!izin(options, 'pindah-sumber', sumber) || !izin(options, 'pindah-tujuan', tujuan)) {
        return gagal('TIDAK_DIIJINKAN', 'Izin membaca sumber atau membuat tujuan ditolak.');
      }
      const meta = vfs.stat(sumber);
      if (!meta) return gagal('TIDAK_DITEMUKAN', 'Sumber tidak ditemukan: ' + sumber);
      if (meta.type !== 'regular') return gagal('JENIS_TIDAK_SESUAI', 'Hanya berkas biasa yang dapat dipindahkan.');
      if (vfs.stat(tujuan)) return gagal('SUDAH_ADA', 'Tujuan sudah ada; penimpaan tidak diizinkan: ' + tujuan);
      const sumberTerurai = vfs.resolve(sumber);
      const tujuanTerurai = vfs.resolve(tujuan);
      if (!sumberTerurai || !tujuanTerurai) return gagal('TIDAK_DITEMUKAN', 'Sumber atau tujuan tidak berada pada filesystem terpasang.');
      if (sumberTerurai.fs !== tujuanTerurai.fs) return gagal('LAYANAN_TIDAK_TERSEDIA', 'Pemindahan lintas filesystem belum didukung.');
      return vfs.rename(sumber, tujuan)
        ? sukses('Berkas dipindahkan: ' + sumber + ' → ' + tujuan)
        : gagal('GAGAL', 'Filesystem menolak pemindahan; sumber dipertahankan.');
    }
    case 'matikan':
    case 'mulai-ulang': {
      const operasi: ShellOperation = command.id === 'matikan' ? 'matikan' : 'mulai-ulang';
      if (!izin(options, operasi, '/')) return gagal('TIDAK_DIIJINKAN', 'Izin operasi sistem ditolak.');
      if (!konfirmasi(options, perintah, '/')) return gagal('KONFIRMASI_DITOLAK', 'Operasi sistem dibatalkan.');
      const layanan = command.id === 'matikan' ? options.matikan : options.mulaiUlang;
      return layanan ? sukses(layanan()) : layananTidakTersedia(command.nama);
    }
  }
}

export function formatMetadataBerkas(meta: FileMetadata): string {
  return [
    'Nama: ' + meta.name,
    'Jenis: ' + meta.type,
    'Ukuran: ' + meta.size + ' byte',
    'Izin: ' + meta.permissions.toString(8),
    'Inode: ' + meta.inode,
  ].join('\n');
}
