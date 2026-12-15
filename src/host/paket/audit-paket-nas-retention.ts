/** Fase 348 — perencana retensi arsip audit. Tidak melakukan I/O atau penghapusan. */
export interface ArsipRetensiAuditNAS {
  nama: string;
  ukuranByte: number;
  dibuatPada: string;
}
export interface KebijakanRetensiAuditNAS {
  maksJumlahArsip: number;
  maksTotalByte: number;
}
export interface RencanaRetensiAuditNAS {
  hapus: string[];
  jumlahSebelum: number;
  jumlahSesudah: number;
  byteSebelum: number;
  byteSesudah: number;
}
const BATAS_JUMLAH = 200;
const BATAS_BYTE = 1024 * 1024 * 1024;

export function rencanakanRetensiAuditNAS(
  arsip: readonly ArsipRetensiAuditNAS[],
  kebijakan: KebijakanRetensiAuditNAS,
): RencanaRetensiAuditNAS {
  if (!Number.isSafeInteger(kebijakan.maksJumlahArsip) || kebijakan.maksJumlahArsip < 1 || kebijakan.maksJumlahArsip > BATAS_JUMLAH ||
      !Number.isSafeInteger(kebijakan.maksTotalByte) || kebijakan.maksTotalByte < 1 || kebijakan.maksTotalByte > BATAS_BYTE) {
    throw new Error('Kebijakan retensi di luar batas aman.');
  }
  if (arsip.length > BATAS_JUMLAH) throw new Error('Jumlah arsip melampaui batas pemeriksaan aman.');
  const nama = new Set<string>();
  for (const item of arsip) {
    if (!/^audit-[a-f0-9]{24}\.nas-archive\.json$/.test(item.nama) || nama.has(item.nama) ||
        !Number.isSafeInteger(item.ukuranByte) || item.ukuranByte < 0 ||
        !Number.isFinite(Date.parse(item.dibuatPada))) {
      throw new Error('Metadata arsip tidak valid; retensi dibatalkan tanpa penghapusan.');
    }
    nama.add(item.nama);
  }
  const terbaru = [...arsip].sort((a, b) => Date.parse(b.dibuatPada) - Date.parse(a.dibuatPada) || b.nama.localeCompare(a.nama));
  const dipertahankan = [...terbaru];
  const hapus: string[] = [];
  let total = dipertahankan.reduce((sum, item) => sum + item.ukuranByte, 0);
  while (dipertahankan.length > kebijakan.maksJumlahArsip || total > kebijakan.maksTotalByte) {
    if (dipertahankan.length <= 1) throw new Error('Arsip terbaru sendiri melampaui kuota; arsip dilindungi dan tidak dihapus.');
    const tertua = dipertahankan.pop()!;
    total -= tertua.ukuranByte;
    hapus.push(tertua.nama);
  }
  return {
    hapus,
    jumlahSebelum: arsip.length,
    jumlahSesudah: dipertahankan.length,
    byteSebelum: arsip.reduce((sum, item) => sum + item.ukuranByte, 0),
    byteSesudah: total,
  };
}
