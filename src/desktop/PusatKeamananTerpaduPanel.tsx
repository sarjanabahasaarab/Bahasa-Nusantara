import React, { useCallback, useEffect, useState } from 'react';
import { RefreshCw, ShieldAlert, ShieldCheck, Clock3, Package, Trash2, SearchCheck } from 'lucide-react';
import { bacaRingkasanKeamananNAS, type RingkasanKeamananNAS } from './settings/layanan-pusat-keamanan-terpadu';
import { bacaRiwayatAuditNAS, type HasilRiwayatAuditNAS, type EntriRiwayatAuditNAS } from './settings/layanan-riwayat-audit-nas';
import { bacaCakupanAuditKeamanan } from './settings/layanan-cakupan-audit-keamanan';
import PengelolaanPerangkatAkunPanel from './PengelolaanPerangkatAkunPanel';

const jumlah = (value?: number) => Number.isSafeInteger(value) ? String(value) : 'Tidak diketahui';
const waktuLokal = (value: string) => new Date(value).toLocaleString('id-ID', { dateStyle: 'medium', timeStyle: 'short' });
const namaTindakan = (value: EntriRiwayatAuditNAS['tindakan']) =>
  value === 'pasang' ? 'Pemasangan aplikasi' : value === 'hapus' ? 'Penghapusan aplikasi' : 'Pemeriksaan paket';

export default function PusatKeamananTerpaduPanel() {
  const [data, setData] = useState<RingkasanKeamananNAS>({ sukses: false, pesan: 'Menyiapkan pemeriksaan keamanan…' });
  const [audit, setAudit] = useState<HasilRiwayatAuditNAS>({ tersedia: false, entri: [], pesan: 'Riwayat audit belum dimuat.' });
  const [memuat, setMemuat] = useState(false);
  const cakupanAudit = bacaCakupanAuditKeamanan();
  const muat = useCallback(async () => {
    setMemuat(true);
    setData(bacaRingkasanKeamananNAS());
    setAudit(await bacaRiwayatAuditNAS(100));
    setMemuat(false);
  }, []);
  useEffect(() => { void muat(); }, [muat]);

  return <><PengelolaanPerangkatAkunPanel /><section className="nsp-unified-security" aria-label="Ringkasan keamanan NAS">
    <header><div><h3>{data.sukses ? <ShieldCheck size={16}/> : <ShieldAlert size={16}/>} Pusat Keamanan Terpadu</h3>
      <p>Ringkasan paket, aplikasi terpasang, integritas, penerbit, dan kapabilitas perangkat.</p></div>
      <button type="button" onClick={() => void muat()} disabled={memuat}><RefreshCw size={14}/>{memuat ? 'Memeriksa…' : 'Periksa ulang'}</button>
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
    </>}
    <section className="nsp-unified-audit" aria-label="Aktivitas keamanan terbaru">
      <header><div><h4><Clock3 size={14}/> Aktivitas keamanan terbaru</h4>
        <p>Rekaman operasi paket NAS yang telah diverifikasi oleh host.</p></div>
        <span className="nsp-unified-audit-count">{audit.tersedia ? audit.entri.length + ' rekaman' : 'Tidak tersedia'}</span>
      </header>
      <div className={'nsp-unified-audit-status'+(audit.tersedia ? ' ready' : '')} role="status">{audit.pesan}</div>
      {audit.tersedia && audit.entri.length > 0 && <ol className="nsp-unified-audit-list">
        {audit.entri.slice(0,5).map((item,index)=><li key={item.waktu+':'+item.tindakan+':'+index}>
          <span className="nsp-unified-audit-icon">{item.tindakan==='pasang'?<Package size={14}/>:item.tindakan==='hapus'?<Trash2 size={14}/>:<SearchCheck size={14}/>}</span>
          <div><b>{namaTindakan(item.tindakan)}</b><span className={item.berhasil?'success':'failure'}>{item.berhasil?'Berhasil':'Gagal'}</span>
            <small>{item.idAplikasi ? 'ID: '+item.idAplikasi : 'Paket NAS'} · {waktuLokal(item.waktu)}</small>
            <p>{item.alasan}</p>
          </div>
        </li>)}
      </ol>}
      {audit.tersedia && audit.entri.length===0 && <p className="nsp-unified-audit-empty">Belum ada aktivitas paket NAS yang tercatat.</p>}
    </section>
    <section className="nsp-audit-coverage" aria-label="Cakupan sumber audit keamanan">
      <header><div><h4>Cakupan sumber audit keamanan</h4>
        <p>Ketersediaan penyedia audit per domain pada host ini.</p></div>
        <span>{cakupanAudit.filter(item => item.status === 'api_tersedia').length} dari {cakupanAudit.length} API tersedia</span>
      </header>
      <ul>{cakupanAudit.map(item => <li key={item.id}>
        <div><b>{item.nama}</b><small>{item.keterangan}</small></div>
        <span className={item.status === 'api_tersedia' ? 'available' : 'unavailable'}>
          {item.status === 'api_tersedia' ? 'API tersedia' : 'Belum tersedia'}
        </span>
      </li>)}</ul>
      <p>Label API tersedia tidak menjamin seluruh aktivitas domain telah direkam. Domain tanpa penyedia audit tidak ditampilkan sebagai terlacak.</p>
    </section>
    <p className="nsp-unified-security-note">Ringkasan dan aktivitas ini hanya inventaris baca-saja. Penerbit terdaftar tidak berarti semua paketnya aman. Integritas dan tanda tangan dinilai terpisah. Riwayat ini mencakup operasi paket NAS, bukan seluruh aktivitas sistem. Status tidak memberikan izin instalasi atau penghapusan.</p>
  </section></>;
}
