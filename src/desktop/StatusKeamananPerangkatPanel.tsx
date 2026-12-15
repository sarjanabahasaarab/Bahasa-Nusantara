import React, { useCallback, useEffect, useState } from 'react';
import { RefreshCw, ShieldAlert, ShieldCheck, Smartphone } from 'lucide-react';
import { bacaStatusKeamananPerangkat, type StatusKeamananPerangkat } from './settings/layanan-status-keamanan-perangkat';

const AWAL: StatusKeamananPerangkat = {
  tersedia: false,
  pesan: 'Memeriksa laporan keamanan perangkat…',
  strongBoxFeatureAdvertised: null,
  counterReadSuccessful: false,
  observedGeneration: null,
  counterStatus: 'UNKNOWN',
  antiRollbackReady: false,
  status: 'STATUS_TIDAK_DIVERIFIKASI',
};

export default function StatusKeamananPerangkatPanel() {
  const [laporan, setLaporan] = useState(AWAL);
  const [memuat, setMemuat] = useState(false);
  const muat = useCallback(() => {
    setMemuat(true);
    setLaporan(bacaStatusKeamananPerangkat());
    setMemuat(false);
  }, []);
  useEffect(() => { muat(); }, [muat]);

  return <section className="nsp-device-security" aria-label="Status keamanan perangkat">
    <header className="nsp-device-security-toolbar">
      <div><h3><Smartphone size={16}/> Keamanan perangkat</h3><p>Inventaris kapabilitas keamanan dari host Android. Bagian ini hanya membaca status, bukan mengubah perlindungan.</p></div>
      <button type="button" onClick={muat} disabled={memuat}><RefreshCw size={14}/> {memuat ? 'Memeriksa…' : 'Periksa ulang'}</button>
    </header>
    <div className={'nsp-device-security-status' + (laporan.tersedia ? ' available' : '')} role="status">
      {laporan.tersedia ? <ShieldCheck size={17}/> : <ShieldAlert size={17}/>}
      <span>{laporan.pesan}</span>
    </div>
    <dl className="nsp-device-security-grid">
      <div><dt>StrongBox KeyStore</dt><dd>{laporan.strongBoxFeatureAdvertised === null ? 'Tidak diketahui' : laporan.strongBoxFeatureAdvertised ? 'Fitur diiklankan perangkat' : 'Fitur tidak diiklankan'}</dd></div>
      <div><dt>Pembacaan counter generasi</dt><dd>{laporan.counterReadSuccessful ? 'Berhasil dibaca' : 'Tidak tersedia / gagal'}</dd></div>
      <div><dt>Status provider counter</dt><dd>{laporan.counterStatus}</dd></div>
      <div><dt>Generasi teramati</dt><dd>{laporan.observedGeneration === null ? 'Tidak tersedia' : laporan.observedGeneration}</dd></div>
      <div className="nsp-device-security-full"><dt>Perlindungan anti-rollback</dt><dd className="not-ready">Belum diverifikasi — tidak aktif</dd></div>
    </dl>
    <p className="nsp-device-security-note">Keberadaan fitur StrongBox atau keberhasilan membaca angka generasi tidak membuktikan adanya counter monotonik tahan rollback. Instalasi paket dan rotasi kunci tidak boleh menganggap laporan ini sebagai izin keamanan.</p>
  </section>;
}
