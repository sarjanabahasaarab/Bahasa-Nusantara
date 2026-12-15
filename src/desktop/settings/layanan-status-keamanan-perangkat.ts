export type StatusCounterKeamanan = 'OK' | 'UNAVAILABLE' | 'IO_ERROR' | 'INVALID_GENERATION' | 'CONFLICT' | 'UNKNOWN';

export interface StatusKeamananPerangkat {
  tersedia: boolean;
  pesan: string;
  strongBoxFeatureAdvertised: boolean | null;
  counterReadSuccessful: boolean;
  observedGeneration: number | null;
  counterStatus: StatusCounterKeamanan;
  antiRollbackReady: false;
  status: string;
}

type JembatanNAS = { bacaStatusKeamananPerangkat?: () => unknown };

function gagal(pesan: string): StatusKeamananPerangkat {
  return {
    tersedia: false,
    pesan,
    strongBoxFeatureAdvertised: null,
    counterReadSuccessful: false,
    observedGeneration: null,
    counterStatus: 'UNKNOWN',
    antiRollbackReady: false,
    status: 'STATUS_TIDAK_DIVERIFIKASI',
  };
}

/** Membaca endpoint Android yang hanya-baca; tidak pernah mengaktifkan keputusan keamanan. */
export function bacaStatusKeamananPerangkat(
  host?: JembatanNAS | null,
): StatusKeamananPerangkat {
  try {
    const kandidat = host === undefined
      ? (typeof window !== 'undefined'
        ? (window as Window & { NusantaraNASBridge?: JembatanNAS }).NusantaraNASBridge
        : undefined)
      : host;
    if (!kandidat || typeof kandidat.bacaStatusKeamananPerangkat !== 'function') {
      return gagal('Host Android tidak menyediakan laporan keamanan perangkat. Informasi perangkat tidak tersedia di lingkungan ini.');
    }
    const mentah = kandidat.bacaStatusKeamananPerangkat();
    const data = typeof mentah === 'string' ? JSON.parse(mentah) : mentah;
    if (!data || typeof data !== 'object' || Array.isArray(data)) {
      return gagal('Respons keamanan perangkat tidak valid.');
    }
    const nilai = data as Record<string, unknown>;
    const generation = nilai.observedGeneration;
    const counterStatus = typeof nilai.counterStatus === 'string' &&
      ['OK', 'UNAVAILABLE', 'IO_ERROR', 'INVALID_GENERATION', 'CONFLICT'].includes(nilai.counterStatus)
      ? nilai.counterStatus as StatusCounterKeamanan : 'UNKNOWN';
    if (nilai.sukses !== true ||
        typeof nilai.strongBoxFeatureAdvertised !== 'boolean' ||
        typeof nilai.counterReadSuccessful !== 'boolean' ||
        (generation !== null && (!Number.isSafeInteger(generation) || (generation as number) < 0)) ||
        typeof nilai.antiRollbackReady !== 'boolean' ||
        nilai.antiRollbackReady !== false ||
        typeof nilai.status !== 'string' || nilai.status.length > 120 ||
        (nilai.counterReadSuccessful && (generation === null || counterStatus !== 'OK')) ||
        (!nilai.counterReadSuccessful && generation !== null)) {
      return gagal('Respons host tidak memenuhi kontrak keamanan fail-closed.');
    }
    return {
      tersedia: true,
      pesan: 'Laporan inventaris keamanan berhasil dibaca dari host Android.',
      strongBoxFeatureAdvertised: nilai.strongBoxFeatureAdvertised,
      counterReadSuccessful: nilai.counterReadSuccessful,
      observedGeneration: generation as number | null,
      counterStatus,
      antiRollbackReady: false,
      status: nilai.status,
    };
  } catch {
    return gagal('Laporan keamanan perangkat gagal dibaca. Tidak ada status perlindungan yang diasumsikan aktif.');
  }
}
