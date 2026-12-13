import React, { useCallback, useEffect, useState } from 'react';
import PengelolaKunciAuditNAS from './PengelolaKunciAuditNAS';
import { RefreshCw, ShieldCheck, AlertTriangle, Clock3, Package, Trash2, SearchCheck, HardDrive, Download } from 'lucide-react';
import { bacaRiwayatAuditNAS, daftarArsipAuditNAS, rotasiAuditNAS, pulihkanArsipAuditNAS, eksporArsipAuditNAS, statusRetensiAuditNAS, terapkanRetensiAuditNAS, statusDialogKonfirmasiArsipAuditNAS, type ArsipRiwayatAuditNAS, type EntriRiwayatAuditNAS, type StatusRetensiAuditNAS, type StatusDialogKonfirmasiArsipAuditNAS } from './settings/layanan-riwayat-audit-nas';

function waktuLokal(nilai: string): string {
  return new Date(nilai).toLocaleString('id-ID', {
    dateStyle: 'medium', timeStyle: 'medium',
  });
}
function namaTindakan(tindakan: EntriRiwayatAuditNAS['tindakan']): string {
  return tindakan === 'pasang' ? 'Pemasangan aplikasi'
    : tindakan === 'hapus' ? 'Penghapusan aplikasi' : 'Pemeriksaan paket';
}

export default function RiwayatAktivitasNAS() {
  const [entri, setEntri] = useState<EntriRiwayatAuditNAS[]>([]);
  const [pesan, setPesan] = useState('Riwayat aktivitas belum dimuat.');
  const [tersedia, setTersedia] = useState(false);
  const [memuat, setMemuat] = useState(false);
  const [arsip, setArsip] = useState<ArsipRiwayatAuditNAS[]>([]);
  const [pesanArsip, setPesanArsip] = useState('Arsip belum dimuat.');
  const [aksiArsip, setAksiArsip] = useState(false);
  const [retensi, setRetensi] = useState<StatusRetensiAuditNAS | null>(null);
  const [aksiRetensi, setAksiRetensi] = useState(false);
  const [statusDialog, setStatusDialog] = useState<StatusDialogKonfirmasiArsipAuditNAS | null>(null);

  const muat = useCallback(async () => {
    setMemuat(true);
    const hasil = await bacaRiwayatAuditNAS(100);
    setTersedia(hasil.tersedia);
    setEntri(hasil.tersedia ? hasil.entri : []);
    setPesan(hasil.pesan);
    setMemuat(false);
  }, []);

  const muatArsip = useCallback(async () => {
    const hasil = await daftarArsipAuditNAS();
    setArsip(hasil.tersedia ? hasil.arsip : []);
    setPesanArsip(hasil.pesan);
  }, []);

  const muatRetensi = useCallback(async () => { setRetensi(await statusRetensiAuditNAS()); }, []);
  const muatStatusDialog = useCallback(async () => { setStatusDialog(await statusDialogKonfirmasiArsipAuditNAS()); }, []);

  const jalankanRetensi = useCallback(async () => {
    if (!window.confirm('Terapkan kebijakan retensi? Arsip lama dapat dihapus permanen setelah seluruh arsip diverifikasi.')) return;
    setAksiRetensi(true);
    const hasil = await terapkanRetensiAuditNAS();
    setPesanArsip(hasil.pesan);
    await Promise.all([muatArsip(), muatRetensi()]);
    setAksiRetensi(false);
  }, [muatArsip, muatRetensi]);

  const putarJurnal = useCallback(async () => {
    setAksiArsip(true);
    const hasil = await rotasiAuditNAS();
    setPesanArsip(hasil.pesan);
    await Promise.all([muat(), muatArsip()]);
    setAksiArsip(false);
  }, [muat, muatArsip]);

  const ekspor = useCallback(async (nama: string) => {
    setAksiArsip(true);
    const hasil = await eksporArsipAuditNAS(nama);
    setPesanArsip(hasil.pesan);
    setAksiArsip(false);
  }, []);

  const pulihkan = useCallback(async (nama: string) => {
    if (!window.confirm('Pulihkan jurnal dari arsip ini? Jurnal aktif harus kosong.')) return;
    setAksiArsip(true);
    const hasil = await pulihkanArsipAuditNAS(nama);
    setPesanArsip(hasil.pesan);
    await Promise.all([muat(), muatArsip()]);
    setAksiArsip(false);
  }, [muat, muatArsip]);

  useEffect(() => { void muat(); void muatArsip(); void muatRetensi(); void muatStatusDialog(); }, [muat, muatArsip, muatRetensi, muatStatusDialog]);

  return <section className="nsp-audit" aria-label="Riwayat aktivitas keamanan">
    <header className="nsp-audit-toolbar">
      <div><h3>Riwayat aktivitas paket NAS</h3><p>Catatan pemeriksaan, pemasangan, dan penghapusan aplikasi .NAS.</p></div>
      <button type="button" onClick={() => void muat()} disabled={memuat}><RefreshCw size={15}/> {memuat ? 'Memuat…' : 'Muat ulang'}</button>
    </header>
    <div className={'nsp-audit-status' + (tersedia ? ' ready' : '')} role="status">
      {tersedia ? <ShieldCheck size={17}/> : <AlertTriangle size={17}/>}
      <span>{pesan}</span>
    </div>
    {tersedia && <div className="nsp-audit-count"><SearchCheck size={14}/> {entri.length} rekaman terbaru telah diverifikasi host</div>}
    {tersedia && entri.length > 0 && <ol className="nsp-audit-list">
      {entri.map((item, index) => <li className="nsp-audit-item" key={item.waktu + ':' + item.tindakan + ':' + index}>
        <span className="nsp-audit-icon">{item.tindakan === 'pasang' ? <Package size={17}/> : item.tindakan === 'hapus' ? <Trash2 size={17}/> : <SearchCheck size={17}/>}</span>
        <div className="nsp-audit-main">
          <div className="nsp-audit-title"><b>{namaTindakan(item.tindakan)}</b><span className={'nsp-audit-result ' + (item.berhasil ? 'success' : 'failure')}>{item.berhasil ? 'Berhasil' : 'Gagal'}</span></div>
          <small>{item.idAplikasi ? 'ID aplikasi: ' + item.idAplikasi : 'Paket NAS'}</small>
          <p>{item.alasan}</p>
          <time dateTime={item.waktu}><Clock3 size={12}/> {waktuLokal(item.waktu)}</time>
        </div>
      </li>)}
    </ol>}
    {tersedia && entri.length === 0 && <p className="nsp-audit-empty">Belum ada aktivitas paket NAS yang tercatat.</p>}
    <p className="nsp-audit-note">Riwayat hanya dapat dibaca melalui host yang memberikan izin. Jika verifikasi jurnal gagal atau akses ditolak, daftar tidak ditampilkan. Catatan ini mencakup operasi paket NAS, bukan seluruh aktivitas sistem.</p>
    <section className="nsp-audit-dialog-status" aria-label="Kesiapan dialog konfirmasi sistem">
      <header className="nsp-audit-toolbar">
        <div><h3>Dialog konfirmasi sistem</h3><p>Memeriksa fasilitas OS yang dipakai sebelum pemulihan arsip.</p></div>
        <button type="button" onClick={() => void muatStatusDialog()}><RefreshCw size={14}/> Periksa ulang</button>
      </header>
      <div className={'nsp-audit-status' + (statusDialog?.tersedia ? ' ready' : '')} role="status">
        {statusDialog?.tersedia ? <ShieldCheck size={16}/> : <AlertTriangle size={16}/>}
        <span>{statusDialog?.pesan ?? 'Status dialog belum diperiksa.'}</span>
      </div>
      {statusDialog && <p className="nsp-audit-note">
        Platform: {statusDialog.platform} · Metode: {statusDialog.metode} · Program: {statusDialog.executable ?? 'tidak diketahui'} · Sesi grafis: {statusDialog.sesiGrafis ? 'terdeteksi' : 'tidak terdeteksi'}.
        Pemeriksaan ini hanya mendeteksi executable dan prasyarat sesi; bukan sertifikasi tampilan dialog.
      </p>}
    </section>
    <section className="nsp-audit-archives" aria-label="Arsip dan pemulihan jurnal audit">
      <header className="nsp-audit-toolbar">
        <div><h3>Arsip &amp; pemulihan jurnal</h3><p>Arsip disimpan privat oleh host. Pemulihan hanya diterima jika jurnal aktif kosong dan arsip lolos verifikasi.</p></div>
        <button type="button" onClick={() => void putarJurnal()} disabled={aksiArsip || !tersedia}><Package size={15}/> {aksiArsip ? 'Memproses…' : 'Arsipkan jurnal'}</button>
      </header>
      <div className="nsp-audit-status" role="status"><ShieldCheck size={16}/><span>{pesanArsip}</span></div>
      <button type="button" onClick={() => void muatArsip()} disabled={aksiArsip}><RefreshCw size={14}/> Muat arsip</button>
      {arsip.length > 0 ? <ol className="nsp-audit-list">{arsip.map(item => <li className="nsp-audit-item" key={item.nama}>
        <span className="nsp-audit-icon"><HardDrive size={17}/></span>
        <div className="nsp-audit-main">
          <div className="nsp-audit-title"><b>{item.nama}</b><span className="nsp-audit-result success">{item.terenkripsi ? 'Terenkripsi · Terverifikasi' : 'Arsip lama · Terverifikasi'}</span></div>
          <small>{item.jumlahEntri} rekaman · {Math.ceil(item.ukuranByte / 1024)} KB</small>
          <p>SHA-256: {item.sha256.slice(0, 24)}…</p>
          <time dateTime={item.dibuatPada}>{waktuLokal(item.dibuatPada)}</time>
          <button type="button" disabled={aksiArsip} onClick={() => void pulihkan(item.nama)}>Pulihkan ke jurnal aktif</button>
          <button type="button" disabled={aksiArsip} onClick={() => void ekspor(item.nama)}><Download size={14}/> Ekspor salinan terverifikasi</button>
        </div>
      </li>)}</ol> : <p className="nsp-audit-empty">Belum ada arsip terverifikasi atau layanan arsip host belum dikonfigurasi.</p>}
      <p className="nsp-audit-note">Pemulihan tidak menimpa jurnal yang masih berisi data. Windows memerlukan adapter ACL NTFS sebelum penyimpanan arsip native dapat diaktifkan.</p>
      <section className="nsp-audit-retention" aria-label="Kuota dan retensi arsip">
        <header className="nsp-audit-toolbar">
          <div><h3>Kuota &amp; retensi penyimpanan</h3><p>{retensi?.pesan ?? 'Status kuota belum dimuat.'}</p></div>
          <button type="button" onClick={() => void jalankanRetensi()} disabled={aksiRetensi || !retensi?.tersedia || !retensi.aktif}>
            <Trash2 size={15}/> {aksiRetensi ? 'Memproses…' : 'Terapkan retensi'}
          </button>
        </header>
        {retensi?.tersedia && <p className="nsp-audit-note">
          Pemakaian: {retensi.jumlahArsip} arsip · {Math.ceil(retensi.totalByte / 1024)} KB
          {retensi.aktif ? ` · Batas: ${retensi.maksJumlahArsip} arsip / ${Math.ceil((retensi.maksTotalByte ?? 0) / 1024)} KB` : ' · Retensi nonaktif'}
        </p>}
        <p className="nsp-audit-note">Pemangkasan hanya berjalan setelah konfirmasi administrator dan verifikasi seluruh arsip. Arsip terbaru selalu dilindungi. Kuota ditetapkan oleh konfigurasi host, bukan dari antarmuka.</p>
      </section>
    </section>
    <PengelolaKunciAuditNAS />
  </section>;
}
