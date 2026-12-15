/**
 * Fase 378 — enumerator aplikasi terpasang lintas platform.
 * Hanya membaca metadata. Tidak menjalankan perintah instalasi/penghapusan.
 * Semua proses dipanggil tanpa shell, dengan batas waktu dan ukuran keluaran.
 */
import { execFile } from 'node:child_process';
import { promisify } from 'node:util';
import type { AplikasiTerpasangDesktop } from '../../desktop/settings/layanan-manajemen-aplikasi';

const execFileAsync = promisify(execFile);
const BATAS_WAKTU_MS = 15_000;
const BATAS_KELUARAN = 12 * 1024 * 1024;

export type PlatformInventarisAplikasi = 'win32' | 'linux' | 'darwin';
export interface OpsiJalankanInventaris {
  platform?: PlatformInventarisAplikasi;
  jalankan?: (program: string, argumen: string[], opsi: { timeout: number; maxBuffer: number; windowsHide: boolean }) => Promise<{ stdout: string }>;
}
export interface HasilInventarisNative {
  berhasil: boolean;
  aplikasi: AplikasiTerpasangDesktop[];
  pesan?: string;
}

async function jalankan(program: string, argumen: string[]) {
  return execFileAsync(program, argumen, {
    timeout: BATAS_WAKTU_MS, maxBuffer: BATAS_KELUARAN, windowsHide: true,
    encoding: 'utf8',
  }) as Promise<{ stdout: string; stderr: string }>;
}

function idAman(value: string): string {
  const hasil = value.toLowerCase().replace(/[^a-z0-9._-]+/g, '.').replace(/^[^a-z0-9]+/, '').slice(0, 110);
  return hasil || 'aplikasi.tidak.dikenal';
}
function aplikasi(id: string, nama: string, versi: string, sumber: string): AplikasiTerpasangDesktop {
  return { id: idAman(id), nama: nama.trim().slice(0, 120), versi: versi.trim().slice(0, 80),
    ukuranByte: null, sumber, status: 'tidak-diketahui', izin: [] };
}
function pastikanDaftarUnik(daftar: AplikasiTerpasangDesktop[]) {
  const dipakai = new Set<string>();
  return daftar.filter(item => {
    if (!item.nama || dipakai.has(item.id)) return false;
    dipakai.add(item.id);
    return true;
  }).slice(0, 2000);
}

function parseLinux(stdout: string) {
  return pastikanDaftarUnik(stdout.split(/\r?\n/).filter(Boolean).map(baris => {
    const [nama, versi] = baris.split('\t');
    return aplikasi('linux.' + (nama ?? ''), nama ?? '', versi ?? '', 'dpkg');
  }));
}
function parseWindows(stdout: string) {
  const data: unknown = JSON.parse(stdout || '[]');
  const daftar = Array.isArray(data) ? data : data && typeof data === 'object' ? [data] : [];
  return pastikanDaftarUnik(daftar.flatMap((nilai): AplikasiTerpasangDesktop[] => {
    if (!nilai || typeof nilai !== 'object') return [];
    const item = nilai as Record<string, unknown>;
    const nama = typeof item.DisplayName === 'string' ? item.DisplayName : '';
    const versi = typeof item.DisplayVersion === 'string' ? item.DisplayVersion : '';
    const id = typeof item.PSChildName === 'string' ? item.PSChildName : nama;
    return nama.trim() ? [aplikasi('windows.' + id, nama, versi, 'Registry Windows')] : [];
  }));
}
function parseMacOS(stdout: string) {
  const data: unknown = JSON.parse(stdout || '{}');
  const root = data && typeof data === 'object' ? data as Record<string, unknown> : {};
  const daftar = Array.isArray(root._items) ? root._items : [];
  return pastikanDaftarUnik(daftar.flatMap((nilai): AplikasiTerpasangDesktop[] => {
    if (!nilai || typeof nilai !== 'object') return [];
    const item = nilai as Record<string, unknown>;
    const nama = typeof item._name === 'string' ? item._name : '';
    const versi = typeof item.version === 'string' ? item.version : '';
    const path = typeof item.path === 'string' ? item.path : nama;
    return nama.trim() ? [aplikasi('macos.' + path, nama, versi, 'System Profiler macOS')] : [];
  }));
}

/** Membaca daftar aplikasi menggunakan katalog paket bawaan sistem operasi. */
export async function bacaInventarisAplikasiHost(
  opsi: OpsiJalankanInventaris = {},
): Promise<HasilInventarisNative> {
  const platform = opsi.platform ?? process.platform;
  const run = opsi.jalankan ?? (async (program, argumen, pengaturan) => {
    const hasil = await jalankan(program, argumen);
    return { stdout: hasil.stdout };
  });
  try {
    let program: string, argumen: string[], parse: (stdout: string) => AplikasiTerpasangDesktop[];
    if (platform === 'linux') {
      program = 'dpkg-query';
      argumen = ['-W', '-f=${binary:Package}\\t${Version}\\n'];
      parse = parseLinux;
    } else if (platform === 'win32') {
      program = 'powershell.exe';
      const skrip = "$ErrorActionPreference='Stop'; $p=@('HKLM:\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\*','HKLM:\\Software\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\*','HKCU:\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\*'); Get-ItemProperty $p -ErrorAction SilentlyContinue | Where-Object { $_.DisplayName } | Select-Object DisplayName,DisplayVersion,PSChildName | ConvertTo-Json -Compress";
      argumen = ['-NoLogo', '-NoProfile', '-NonInteractive', '-Command', skrip];
      parse = parseWindows;
    } else if (platform === 'darwin') {
      program = 'system_profiler';
      argumen = ['SPApplicationsDataType', '-json'];
      parse = parseMacOS;
    } else {
      return { berhasil: false, aplikasi: [], pesan: 'Platform ini belum didukung untuk inventaris aplikasi.' };
    }
    const hasil = await run(program, argumen, { timeout: BATAS_WAKTU_MS, maxBuffer: BATAS_KELUARAN, windowsHide: true });
    const daftar = parse(hasil.stdout);
    return { berhasil: true, aplikasi: daftar, pesan: daftar.length ? undefined : 'Perintah berhasil, tetapi tidak ada aplikasi yang dapat dibaca dari katalog sistem.' };
  } catch {
    return { berhasil: false, aplikasi: [], pesan: 'Inventaris native gagal dibaca. Periksa ketersediaan katalog paket dan izin host.' };
  }
}
