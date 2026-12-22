/**
 * Fase 520 — otoritas kapabilitas proses yang terikat generasi proses.
 *
 * Factory ini memisahkan API pembaca dari kontrol kernel. Hanya pemegang
 * handle kontrol yang dikembalikan saat bootstrap kernel dapat mendaftarkan
 * proses, memberi/mencabut izin, atau mengakhiri generasi proses.
 * Ini model runtime yang dapat diuji; pengikatan ke syscall/kernel native
 * dan penyimpanan generasi dari scheduler masih merupakan integrasi berikutnya.
 */
import type { ProcessCapability } from './process-capabilities';

export interface IdentitasGenerasiProsesNASV1 {
  readonly pid: number;
  readonly generasi: string;
}

interface Grant {
  readonly kapabilitas: ProcessCapability;
  readonly cakupan: string;
}

interface ProsesAktif {
  readonly identitas: IdentitasGenerasiProsesNASV1;
  readonly grants: Grant[];
  aktif: boolean;
}

const KAPABILITAS = new Set<ProcessCapability>([
  'filesystem.read', 'filesystem.write', 'filesystem.traverse',
  'filesystem.create', 'filesystem.delete', 'filesystem.copy', 'filesystem.move',
  'system.inspect', 'process.inspect', 'memory.inspect', 'network.inspect', 'system.power',
]);
const ID = /^[A-Za-z0-9_-]{8,128}$/;

function validPid(pid: number): boolean {
  return Number.isSafeInteger(pid) && pid > 0;
}
function normalisasiCakupan(path: string): string | null {
  if (typeof path !== 'string' || !path.startsWith('/') || path.includes('\\') || path.includes('\0')) return null;
  const segmen: string[] = [];
  for (const bagian of path.split('/')) {
    if (!bagian || bagian === '.') continue;
    if (bagian === '..') {
      if (!segmen.length) return null;
      segmen.pop();
    } else segmen.push(bagian);
  }
  return '/' + segmen.join('/');
}
function dalamCakupan(path: string, cakupan: string): boolean {
  return cakupan === '/' || path === cakupan || path.startsWith(cakupan + '/');
}
function kunci(pid: number, generasi: string): string {
  return pid + ':' + generasi;
}

export function buatOtoritasKapabilitasKernelNASV1() {
  const proses = new Map<string, ProsesAktif>();
  const generasiAktifPerPid = new Map<number, string>();

  function identitasValid(i: IdentitasGenerasiProsesNASV1): boolean {
    return !!i && validPid(i.pid) && typeof i.generasi === 'string' && ID.test(i.generasi);
  }

  const kontrolKernel = Object.freeze({
    daftarkanProses(i: IdentitasGenerasiProsesNASV1): boolean {
      if (!identitasValid(i) || generasiAktifPerPid.has(i.pid)) return false;
      const id = Object.freeze({ pid: i.pid, generasi: i.generasi });
      proses.set(kunci(i.pid, i.generasi), { identitas: id, grants: [], aktif: true });
      generasiAktifPerPid.set(i.pid, i.generasi);
      return true;
    },

    berikan(i: IdentitasGenerasiProsesNASV1, kapabilitas: ProcessCapability, cakupan = '/'): boolean {
      if (!identitasValid(i) || !KAPABILITAS.has(kapabilitas)) return false;
      const normal = normalisasiCakupan(cakupan);
      if (normal === null) return false;
      if (generasiAktifPerPid.get(i.pid) !== i.generasi) return false;
      const record = proses.get(kunci(i.pid, i.generasi));
      if (!record?.aktif || record.grants.some(g => g.kapabilitas === kapabilitas && g.cakupan === normal)) return false;
      record.grants.push(Object.freeze({ kapabilitas, cakupan: normal }));
      return true;
    },

    cabut(i: IdentitasGenerasiProsesNASV1, kapabilitas: ProcessCapability, cakupan = '/'): boolean {
      if (!identitasValid(i) || !KAPABILITAS.has(kapabilitas)) return false;
      const normal = normalisasiCakupan(cakupan);
      if (normal === null || generasiAktifPerPid.get(i.pid) !== i.generasi) return false;
      const record = proses.get(kunci(i.pid, i.generasi));
      if (!record?.aktif) return false;
      const idx = record.grants.findIndex(g => g.kapabilitas === kapabilitas && g.cakupan === normal);
      if (idx < 0) return false;
      record.grants.splice(idx, 1);
      return true;
    },

    akhiriProses(i: IdentitasGenerasiProsesNASV1): boolean {
      if (!identitasValid(i) || generasiAktifPerPid.get(i.pid) !== i.generasi) return false;
      const record = proses.get(kunci(i.pid, i.generasi));
      if (!record?.aktif) return false;
      record.aktif = false;
      record.grants.splice(0);
      generasiAktifPerPid.delete(i.pid);
      return true;
    },
  });

  const pembaca = Object.freeze({
    aktif(i: IdentitasGenerasiProsesNASV1): boolean {
      if (!identitasValid(i) || generasiAktifPerPid.get(i.pid) !== i.generasi) return false;
      return proses.get(kunci(i.pid, i.generasi))?.aktif === true;
    },

    memiliki(i: IdentitasGenerasiProsesNASV1, kapabilitas: ProcessCapability, sumberDaya = '/'): boolean {
      if (!identitasValid(i) || !KAPABILITAS.has(kapabilitas)) return false;
      const normal = normalisasiCakupan(sumberDaya);
      if (normal === null || generasiAktifPerPid.get(i.pid) !== i.generasi) return false;
      const record = proses.get(kunci(i.pid, i.generasi));
      return !!record?.aktif && record.grants.some(g =>
        g.kapabilitas === kapabilitas && dalamCakupan(normal, g.cakupan));
    },

    daftar(i: IdentitasGenerasiProsesNASV1): readonly Readonly<Grant>[] {
      if (!identitasValid(i) || generasiAktifPerPid.get(i.pid) !== i.generasi) return Object.freeze([]);
      const record = proses.get(kunci(i.pid, i.generasi));
      return Object.freeze(record?.aktif ? record.grants.map(g => Object.freeze({ ...g })) : []);
    },

    statistik(): { prosesAktif: number; totalGrant: number } {
      let totalGrant = 0;
      for (const record of proses.values()) if (record.aktif) totalGrant += record.grants.length;
      return { prosesAktif: generasiAktifPerPid.size, totalGrant };
    },
  });

  return Object.freeze({ kontrolKernel, pembaca });
}
