/** Fase 505 — normalisasi inventaris sistem dari host native tepercaya. */
export interface IdentitasSistem {
  namaOs?: string; edisi?: string; versi?: string; build?: string;
  arsitektur?: string; kernel?: string; desktop?: string; bahasa?: string; lisensi?: string;
}
export interface InventarisPerangkat {
  prosesor?: string; intiLogis?: number; ramTotalMb?: number; gpu?: string;
  penyimpananTotalBytes?: number; firmware?: string; layar?: string;
  perangkatAudio?: string; jaringan?: string;
}
export interface InventarisPerangkatLunak {
  kernelVersi?: string; desktopVersi?: string; sistemBerkas?: string;
  runtime?: string[]; driverTerpasang?: number;
}
export interface InformasiSistem {
  identitas: IdentitasSistem;
  perangkat: InventarisPerangkat;
  perangkatLunak: InventarisPerangkatLunak;
}
const teks = (nilai: unknown): string | undefined =>
  typeof nilai === 'string' && nilai.trim().length > 0 && nilai.length <= 180 ? nilai.trim() : undefined;
const angka = (nilai: unknown, batas: number): number | undefined =>
  typeof nilai === 'number' && Number.isSafeInteger(nilai) && nilai >= 0 && nilai <= batas ? nilai : undefined;

/** Menolak bentuk respons yang tidak dikenal dan hanya mengambil properti yang diizinkan. */
export function normalisasiInformasiSistem(data: unknown): InformasiSistem | undefined {
  if (!data || typeof data !== 'object' || Array.isArray(data)) return undefined;
  const sumber = data as Record<string, unknown>;
  const identitas = sumber.identitas && typeof sumber.identitas === 'object' && !Array.isArray(sumber.identitas)
    ? sumber.identitas as Record<string, unknown> : {};
  const perangkat = sumber.perangkat && typeof sumber.perangkat === 'object' && !Array.isArray(sumber.perangkat)
    ? sumber.perangkat as Record<string, unknown> : {};
  const perangkatLunak = sumber.perangkatLunak && typeof sumber.perangkatLunak === 'object' && !Array.isArray(sumber.perangkatLunak)
    ? sumber.perangkatLunak as Record<string, unknown> : {};
  const runtime = Array.isArray(perangkatLunak.runtime)
    ? perangkatLunak.runtime.filter((item): item is string => typeof item === 'string' && item.length > 0 && item.length <= 100).slice(0, 40)
    : undefined;
  return {
    identitas: {
      namaOs: teks(identitas.namaOs), edisi: teks(identitas.edisi), versi: teks(identitas.versi),
      build: teks(identitas.build), arsitektur: teks(identitas.arsitektur), kernel: teks(identitas.kernel),
      desktop: teks(identitas.desktop), bahasa: teks(identitas.bahasa), lisensi: teks(identitas.lisensi),
    },
    perangkat: {
      prosesor: teks(perangkat.prosesor), intiLogis: angka(perangkat.intiLogis, 4096),
      ramTotalMb: angka(perangkat.ramTotalMb, 16 * 1024 * 1024), gpu: teks(perangkat.gpu),
      penyimpananTotalBytes: angka(perangkat.penyimpananTotalBytes, Number.MAX_SAFE_INTEGER),
      firmware: teks(perangkat.firmware), layar: teks(perangkat.layar),
      perangkatAudio: teks(perangkat.perangkatAudio), jaringan: teks(perangkat.jaringan),
    },
    perangkatLunak: {
      kernelVersi: teks(perangkatLunak.kernelVersi), desktopVersi: teks(perangkatLunak.desktopVersi),
      sistemBerkas: teks(perangkatLunak.sistemBerkas), runtime,
      driverTerpasang: angka(perangkatLunak.driverTerpasang, 100000),
    },
  };
}
