/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Jembatan izin manifest NAS ke registry kapabilitas proses NUSANTARA OS.
 * Grant hanya dapat berhasil ketika provider ProcessManager mengidentifikasi
 * konteks kernel tepercaya sebagai proses aktif.
 */
import type { ProcessManager } from '../runtime/os/process/manager';
import type { ProcessCapability } from '../runtime/os/security/process-capabilities';
import { validasiDaftarIzinNAS } from './nas-runtime';
import type { IzinNAS } from './nas';

export interface HasilKapabilitasProsesNAS {
  sukses: boolean;
  kapabilitasDiberikan: readonly ProcessCapability[];
  pesan: string;
}

function normalisasiAkarAplikasi(jalur: string): string | null {
  if (typeof jalur !== 'string' || !jalur.startsWith('/') ||
      jalur.includes('\\') || jalur.includes('\0') || jalur === '/' ||
      jalur.endsWith('/')) return null;
  const bagian = jalur.split('/').slice(1);
  if (bagian.some(p => !p || p === '.' || p === '..')) return null;
  return '/' + bagian.join('/');
}

/**
 * Mengubah hanya izin berkas NAS menjadi kapabilitas VFS yang benar-benar ada.
 * Izin jaringan/perangkat ditolak sampai syscall dan adapter native terkait tersedia.
 * Fungsi ini tidak membuat proses dan tidak menerima PID dari aplikasi: pemanggil
 * host harus memberikan PID proses yang baru dibuat, sedangkan ProcessManager
 * memverifikasi bahwa pemberi grant adalah konteks kernel aktif.
 */
export function berikanKapabilitasProsesNAS(
  processes: ProcessManager,
  pid: number,
  izin: readonly IzinNAS[],
  akarAplikasi: string,
): HasilKapabilitasProsesNAS {
  const kosong: readonly ProcessCapability[] = [];
  const galatIzin = validasiDaftarIzinNAS(izin);
  if (galatIzin) return { sukses: false, kapabilitasDiberikan: kosong, pesan: galatIzin };
  if (!Number.isSafeInteger(pid) || pid <= 0) {
    return { sukses: false, kapabilitasDiberikan: kosong, pesan: 'PID aplikasi NAS tidak valid.' };
  }
  const akar = normalisasiAkarAplikasi(akarAplikasi);
  if (!akar) {
    return { sukses: false, kapabilitasDiberikan: kosong, pesan: 'Akar aplikasi harus berupa jalur absolut aman dan bukan akar sistem.' };
  }

  const belumDidukung = izin.filter(i => i !== 'berkas-baca' && i !== 'berkas-tulis');
  if (belumDidukung.length) {
    return {
      sukses: false,
      kapabilitasDiberikan: kosong,
      pesan: 'Kapabilitas belum tersedia pada VFS proses: ' + belumDidukung.join(', ') + '. Tidak ada hak yang diberikan.',
    };
  }

  const dibutuhkan = new Set<ProcessCapability>();
  if (izin.includes('berkas-baca')) dibutuhkan.add('filesystem.read');
  if (izin.includes('berkas-tulis')) {
    dibutuhkan.add('filesystem.write');
    dibutuhkan.add('filesystem.create');
  }
  if (dibutuhkan.size) dibutuhkan.add('filesystem.traverse');

  const diberikan: ProcessCapability[] = [];
  for (const capability of dibutuhkan) {
    if (!processes.grant_capability(pid, capability, akar)) {
      // Rollback hanya grant yang dibuat oleh pemanggilan ini.
      for (const sebelumnya of diberikan.reverse()) {
        processes.revoke_capability(pid, sebelumnya, akar);
      }
      return {
        sukses: false,
        kapabilitasDiberikan: kosong,
        pesan: 'Pemberian kapabilitas ditolak oleh ProcessManager untuk ' + capability + '.',
      };
    }
    diberikan.push(capability);
  }

  return {
    sukses: true,
    kapabilitasDiberikan: diberikan,
    pesan: diberikan.length
      ? 'Kapabilitas NAS diberikan dengan cakupan ' + akar + '.'
      : 'Aplikasi NAS tidak meminta kapabilitas VFS.',
  };
}
