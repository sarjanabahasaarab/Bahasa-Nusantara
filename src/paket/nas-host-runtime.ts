/**
 * Fase 341 — adaptor mesin paket NAS ke orkestrator host tepercaya.
 * Jalur istimewa ditetapkan proses host, bukan renderer.
 */
import { safeFS, safePath } from '../compiler/llvm/node-compat';
import { periksaPaketNAS, pasangPaketNAS, hapusPaketNAS as hapusPaketIntiNAS, type TargetNAS } from './nas';
import { daftarAplikasiNAS } from './nas-manager';
import { bacaTrustStoreNAS } from './nas-trust-store';
import type { MesinPaketHostNAS, PratinjauHostNAS } from './nas-host-service';

export interface OpsiMesinPaketNASHost {
  direktoriAplikasi: string;
  lokasiTrustStore: string;
  pilihBerkasNative(): Promise<string | null>;
  targetHost: TargetNAS;
  abiHost?: string;
  batasUkuranPaketByte?: number;
}
const ID_VALID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;

function kompatibel(target: TargetNAS, targetHost: TargetNAS, abi?: string, abiHost?: string): boolean {
  return (target === targetHost || target === 'lintas-platform') && (!abi || (typeof abiHost === 'string' && abi === abiHost));
}

function verifikasiTepercaya(jalur: string, lokasi: string) {
  const store = bacaTrustStoreNAS(lokasi);
  for (const penerbit of store.penerbit) {
    for (const kunci of penerbit.kunci.filter(item => item.status === 'tepercaya')) {
      const hasil = periksaPaketNAS(jalur, { wajibDitandatangani: true, kunciPublikTepercayaPEM: kunci.kunciPublikPEM });
      if (hasil.sukses && hasil.manifest && hasil.penerbit === penerbit.id && hasil.tepercaya) {
        return { hasil, pem: kunci.kunciPublikPEM };
      }
    }
  }
  throw new Error('Paket tidak memiliki tanda tangan valid dari penerbit yang masih tepercaya.');
}

/** Adaptor konkret; host tetap wajib menyediakan dialog native dan proteksi ACL OS. */
export function buatMesinPaketNASHost(opsi: OpsiMesinPaketNASHost): MesinPaketHostNAS {
  const root = safePath.resolve(opsi.direktoriAplikasi);
  const batas = opsi.batasUkuranPaketByte ?? 256 * 1024 * 1024;
  const periksa = (jalur: string): { preview: PratinjauHostNAS; pem: string } => {
    const stat = safeFS.lstatSync(jalur);
    if (!stat || !stat.isFile() || stat.isSymbolicLink() || stat.size > batas) {
      throw new Error('Paket NAS harus berupa berkas biasa dan tidak melebihi batas ukuran host.');
    }
    const verifikasi = verifikasiTepercaya(jalur, opsi.lokasiTrustStore);
    const m = verifikasi.hasil.manifest!;
    const cocok = kompatibel(m.target, opsi.targetHost, m.abi, opsi.abiHost);
    const alasan = cocok ? [] : ['Target atau ABI paket tidak cocok dengan host ini.'];
    return {
      pem: verifikasi.pem,
      preview: {
        idAplikasi: m.id, nama: m.nama, versi: m.versi, penerbit: verifikasi.hasil.penerbit || '',
        ditandatangani: verifikasi.hasil.ditandatangani === true,
        penerbitTepercaya: verifikasi.hasil.tepercaya === true, targetKompatibel: cocok,
        ukuranByte: stat.size, izin: [...m.izin],
        dapatDipasang: cocok && verifikasi.hasil.ditandatangani === true && verifikasi.hasil.tepercaya === true,
        alasan,
      },
    };
  };
  return {
    async pilihPaketNAS() {
      const jalur = await opsi.pilihBerkasNative();
      if (jalur === null) return null;
      if (typeof jalur !== 'string' || !jalur.trim()) throw new Error('Dialog native mengembalikan lokasi paket tidak valid.');
      return safePath.resolve(jalur);
    },
    async periksaPaketNAS(jalurTerpilih) { return periksa(jalurTerpilih).preview; },
    async pasangPaketNAS(jalurTerpilih, izinDisetujui) {
      try {
        const { preview, pem } = periksa(jalurTerpilih);
        if (!preview.dapatDipasang) return { sukses: false, pesan: preview.alasan.join(' ') || 'Paket tidak memenuhi kebijakan host.' };
        if (izinDisetujui.some(izin => !preview.izin.includes(izin))) return { sukses: false, pesan: 'Persetujuan memuat izin yang tidak diminta paket.' };
        const tujuan = safePath.resolve(safePath.join(root, preview.idAplikasi));
        if (safePath.dirname(tujuan) !== root) return { sukses: false, pesan: 'Tujuan instalasi keluar dari direktori aplikasi host.' };
        const hasil = pasangPaketNAS(jalurTerpilih, tujuan, { wajibDitandatangani: true, kunciPublikTepercayaPEM: pem });
        return { sukses: hasil.sukses, idAplikasi: hasil.manifest?.id, nama: hasil.manifest?.nama, versi: hasil.manifest?.versi, pesan: hasil.pesan };
      } catch (error) {
        return { sukses: false, pesan: error instanceof Error ? error.message : 'Pemeriksaan host gagal.' };
      }
    },
    async daftarAplikasiNAS() {
      const hasil = daftarAplikasiNAS(root);
      if (!hasil.sukses) throw new Error(hasil.pesan);
      return hasil.aplikasi.map(app => ({ id: app.id, nama: app.nama, versi: app.versi }));
    },
    async hapusPaketNAS(idAplikasi) {
      if (!ID_VALID.test(idAplikasi)) return { sukses: false, pesan: 'ID aplikasi tidak valid.' };
      const inventaris = daftarAplikasiNAS(root);
      if (!inventaris.sukses) return { sukses: false, pesan: inventaris.pesan };
      const app = inventaris.aplikasi.find(item => item.id === idAplikasi);
      if (!app) return { sukses: false, pesan: 'Aplikasi tidak ditemukan pada inventaris host.' };
      const tujuan = safePath.resolve(safePath.join(root, idAplikasi));
      if (safePath.resolve(app.direktori) !== tujuan || safePath.dirname(tujuan) !== root) {
        return { sukses: false, pesan: 'Lokasi aplikasi tidak cocok dengan direktori milik host.' };
      }
      const hasil = hapusPaketIntiNAS(tujuan, idAplikasi);
      return { sukses: hasil.sukses, pesan: hasil.pesan };
    },
  };
}
