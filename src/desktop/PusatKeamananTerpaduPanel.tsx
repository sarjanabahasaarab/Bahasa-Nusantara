import React, { useCallback, useEffect, useState } from 'react';
import { RefreshCw, ShieldAlert, ShieldCheck } from 'lucide-react';

type Ringkasan = {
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

type Bridge = { bacaRingkasanPusatKeamanan?: () => unknown };

function baca(): Ringkasan {
  try {
    const bridge = typeof window !== 'undefined'
      ? (window as Window & { NusantaraNASBridge?: Bridge }).NusantaraNASBridge
      : undefined;
    if (!bridge || typeof bridge.bacaRingkasanPusatKeamanan !== 'function') {
      return { sukses: false, pesan: 'Host Android belum menyediakan ringkasan keamanan terpadu.' };
    }
    const raw = bridge.bacaRingkasanPusatKeamanan();
    const value = (typeof raw === 'string' ? JSON.parse(raw) : raw) as Ringkasan;
    if (!value || value.sukses !== true || value.mode !== 'READ_ONLY_INVENTORY' ||
        !value.perangkat || value.perangkat.antiRollbackReady !== false) {
      return { sukses: false, pesan: value?.pesan || 'Ringkasan keamanan tidak memenuhi kontrak fail-closed.' };
    }
    const fields: (keyof Ringkasan)[] = [
      'jumlahPaket','ditandatanganiTepercaya','ditandatanganiBelumTepercaya',
      'tanpaTandaTangan','temuanKatalog','jumlahPenerbit','jumlahTerpasang',
      'instalasiSehat','instalasiBermasalah','instalasiDitandatanganiTepercaya',
      'instalasiDitandatanganiBelumTepercaya','instalasiTanpaTandaTangan',
      'instalasiTandaTanganTidakValid','instalasiTrustStoreTidakTersedia',
    ];
    for (const key of fields) {
      const count = value[key];
      if (!Number.isSafeInteger(count) || (count as number) < 0) {
        return { sukses: false, pesan: 'Ringkasan keamanan berisi jumlah yang tidak valid.' };
      }
    }
    if (typeof value.perangkat.strongBoxFeatureAdvertised !== 'boolean' ||
        typeof value.perangkat.counterReadSuccessful !== 'boolean' ||
        typeof value.perangkat.counterStatus !== 'string' ||
        (value.perangkat.observedGeneration !== null &&
          (!Number.isSafeInteger(value.perangkat.observedGeneration) || value.perangkat.observedGeneration < 0))) {
      return { sukses: false, pesan: 'Inventaris perangkat tidak memenuhi kontrak keamanan.' };
    }
    return value;
  } catch {
    return { sukses: false, pesan: 'Ringkasan keamanan gagal dibaca; status tidak diasumsikan aman.' };
  }
}

const jumlah = (value?: number) => Number.isSafeInteger(value) ? String(value) : 'Tidak diketahui';

export default function PusatKeamananTerpaduPanel() {
  const [data, setData] = useState<Ringkasan>({ sukses: false, pesan: 'Menyiapkan pemeriksaan keamanan…' });
  const [memuat, setMemuat] = useState(false);
  const muat = useCallback(() => {
    setMemuat(true);
    setData(baca());
    setMemuat(false);
  }, []);
  useEffect(() => { muat(); }, [muat]);

  return <section className="nsp-unified-security" aria-label="Ringkasan keamanan NAS">
    <header><div><h3>{data.sukses ? <ShieldCheck size={16}/> : <ShieldAlert size={16}/>} Pusat Keamanan Terpadu</h3>
      <p>Ringkasan paket, aplikasi terpasang, integritas, penerbit, dan kapabilitas perangkat.</p></div>
      <button type="button" onClick={muat} disabled={memuat}><RefreshCw size={14}/>{memuat ? 'Memeriksa…' : 'Periksa ulang'}</button>
    </header>
    <div className={'nsp-unified-security-banner'+(data.sukses ? ' ready' : '')} role="status">
      {data.pesan || (data.sukses ? 'Inventaris berhasil dibaca.' : 'Status tidak tersedia.')}
    </div>
    {data.sukses && <>
      <div className="nsp-unified-security-grid">
        <div><small>Paket dalam katalog</small><b>{jumlah(data.jumlahPaket)}</b></div>
        <div><small>Aplikasi terpasang</small><b>{jumlah(data.jumlahTerpasang)}</b></div>
        <div><small>Penerbit terdaftar</small><b>{jumlah(data.jumlahPenerbit)}</b></div>
        <div><small>Temuan katalog</small><b>{jumlah(data.temuanKatalog)}</b></div>
        <div><small>Instalasi sehat</small><b>{jumlah(data.instalasiSehat)}</b></div>
        <div><small>Instalasi bermasalah</small><b>{jumlah(data.instalasiBermasalah)}</b></div>
        <div><small>Paket bertanda tangan tepercaya</small><b>{jumlah(data.ditandatanganiTepercaya)}</b></div>
        <div><small>Paket belum tepercaya / tanpa tanda tangan</small><b>{jumlah(data.ditandatanganiBelumTepercaya)} / {jumlah(data.tanpaTandaTangan)}</b></div>
      </div>
      <h4>Status perangkat</h4>
      <dl className="nsp-unified-security-device">
        <div><dt>StrongBox</dt><dd>{data.perangkat?.strongBoxFeatureAdvertised ? 'Fitur diiklankan' : 'Tidak diiklankan'}</dd></div>
        <div><dt>Counter generasi</dt><dd>{data.perangkat?.counterReadSuccessful ? 'Berhasil dibaca' : 'Tidak tersedia / gagal'}</dd></div>
        <div><dt>Status anti-rollback</dt><dd>Belum diverifikasi — tidak aktif</dd></div>
      </dl>
      <p className="nsp-unified-security-note">Ringkasan ini hanya inventaris baca-saja. Penerbit terdaftar tidak berarti semua paketnya aman. Integritas dan tanda tangan dinilai terpisah. Status ini tidak memberikan izin instalasi atau penghapusan.</p>
    </>}
  </section>;
}
