export type RingkasanKeamananNAS = {
  sukses: boolean;
  pesan?: string;
  mode?: string;
  jumlahPaket?: number;
  ditandatanganiTepercaya?: number;
  ditandatanganiBelumTepercaya?: number;
  tanpaTandaTangan?: number;
  temuanKatalog?: number;
  jumlahPenerbit?: number;
  jumlahTerpasang?: number;
  instalasiSehat?: number;
  instalasiBermasalah?: number;
  instalasiDitandatanganiTepercaya?: number;
  instalasiDitandatanganiBelumTepercaya?: number;
  instalasiTanpaTandaTangan?: number;
  instalasiTandaTanganTidakValid?: number;
  instalasiTrustStoreTidakTersedia?: number;
  perangkat?: {
    strongBoxFeatureAdvertised: boolean;
    counterReadSuccessful: boolean;
    counterStatus: string;
    observedGeneration: number | null;
    antiRollbackReady: false;
  };
};

export function validasiRingkasanKeamananNAS(value: unknown): value is RingkasanKeamananNAS {
  if (!value || typeof value !== 'object' || Array.isArray(value)) return false;
  const data = value as Record<string, any>;
  if (data.sukses !== true || data.mode !== 'READ_ONLY_INVENTORY' ||
      !data.perangkat || data.perangkat.antiRollbackReady !== false) return false;
  const fields = [
    'jumlahPaket','ditandatanganiTepercaya','ditandatanganiBelumTepercaya',
    'tanpaTandaTangan','temuanKatalog','jumlahPenerbit','jumlahTerpasang',
    'instalasiSehat','instalasiBermasalah','instalasiDitandatanganiTepercaya',
    'instalasiDitandatanganiBelumTepercaya','instalasiTanpaTandaTangan',
    'instalasiTandaTanganTidakValid','instalasiTrustStoreTidakTersedia',
  ];
  if (!fields.every(key => Number.isSafeInteger(data[key]) && data[key] >= 0)) return false;
  const device = data.perangkat;
  if (typeof device.strongBoxFeatureAdvertised !== 'boolean' ||
      typeof device.counterReadSuccessful !== 'boolean' ||
      typeof device.counterStatus !== 'string' ||
      (device.observedGeneration !== null &&
        (!Number.isSafeInteger(device.observedGeneration) || device.observedGeneration < 0))) return false;
  if (device.counterReadSuccessful && (device.observedGeneration === null || device.counterStatus !== 'OK')) return false;
  if (!device.counterReadSuccessful && device.observedGeneration !== null) return false;
  return true;
}

type Bridge = { bacaRingkasanPusatKeamanan?: () => unknown };

/** Membaca dan memvalidasi ringkasan native; kegagalan tidak pernah dianggap aman. */
export function bacaRingkasanKeamananNAS(host?: Bridge | null): RingkasanKeamananNAS {
  try {
    const bridge = host === undefined
      ? (typeof window !== 'undefined'
        ? (window as Window & { NusantaraNASBridge?: Bridge }).NusantaraNASBridge
        : undefined)
      : host;
    if (!bridge || typeof bridge.bacaRingkasanPusatKeamanan !== 'function') {
      return { sukses: false, pesan: 'Host Android belum menyediakan ringkasan keamanan terpadu.' };
    }
    const raw = bridge.bacaRingkasanPusatKeamanan();
    const value = typeof raw === 'string' ? JSON.parse(raw) : raw;
    if (!validasiRingkasanKeamananNAS(value)) {
      const message = value && typeof value === 'object' && typeof (value as any).pesan === 'string'
        ? (value as any).pesan : 'Ringkasan keamanan tidak memenuhi kontrak fail-closed.';
      return { sukses: false, pesan: message };
    }
    return value;
  } catch {
    return { sukses: false, pesan: 'Ringkasan keamanan gagal dibaca; status tidak diasumsikan aman.' };
  }
}
