/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import React, { useCallback, useEffect, useMemo, useState } from 'react';
import {
  AlertCircle, Archive, CheckCircle2, Clock3, FileCheck2, History,
  Package, RefreshCw, Search, ShieldCheck, Store,
} from 'lucide-react';
import {
  periksaAdapterHostNAS,
  type AdapterHostNAS,
} from '../paket/nas-host-bridge';
import type { EntriKatalogNAS } from '../paket/nas-catalog';
import type { AplikasiNASTerpasang, StatusKesehatanAplikasiNAS } from '../paket/nas-manager';
import type { VersiRiwayatNAS } from '../paket/nas-history';

declare global {
  interface Window {
    nusantaraOS?: { nas?: unknown };
  }
}

type BagianPusat = 'katalog' | 'terpasang' | 'kesehatan' | 'riwayat';
type DataPusat =
  | { jenis: 'katalog'; paket: EntriKatalogNAS[]; temuan: string[]; pesan: string }
  | { jenis: 'terpasang'; aplikasi: AplikasiNASTerpasang[]; temuan: string[]; pesan: string }
  | { jenis: 'kesehatan'; aplikasi: StatusKesehatanAplikasiNAS[]; temuan: string[]; pesan: string }
  | { jenis: 'riwayat'; riwayat: VersiRiwayatNAS[]; pesan: string };

const bagian: Array<{ id: BagianPusat; label: string; ikon: React.ComponentType<{ className?: string }> }> = [
  { id: 'katalog', label: 'Katalog', ikon: Store },
  { id: 'terpasang', label: 'Terpasang', ikon: Package },
  { id: 'kesehatan', label: 'Kesehatan', ikon: ShieldCheck },
  { id: 'riwayat', label: 'Riwayat versi', ikon: History },
];

function ukuran(byte: number): string {
  if (byte < 1024) return byte + ' B';
  if (byte < 1024 * 1024) return (byte / 1024).toFixed(1) + ' KB';
  return (byte / (1024 * 1024)).toFixed(1) + ' MB';
}

export default function StudioPusatAplikasiNAS() {
  const [aktif, setAktif] = useState<BagianPusat>('katalog');
  const [pencarian, setPencarian] = useState('');
  const [data, setData] = useState<DataPusat | null>(null);
  const [memuat, setMemuat] = useState(false);
  const [galat, setGalat] = useState('');
  const [penyegaran, setPenyegaran] = useState(0);
  const [adapter, setAdapter] = useState<AdapterHostNAS | null>(null);
  const [alasanAdapter, setAlasanAdapter] = useState('Memeriksa koneksi host NUSANTARA OS…');

  const muatData = useCallback(async (host: AdapterHostNAS, bagianAktif: BagianPusat) => {
    switch (bagianAktif) {
      case 'katalog': {
        const hasil = await host.bacaKatalog();
        if (!hasil.sukses) throw new Error(hasil.pesan);
        return { jenis: 'katalog', paket: hasil.paket, temuan: hasil.temuan, pesan: hasil.pesan } as DataPusat;
      }
      case 'terpasang': {
        const hasil = await host.bacaAplikasiTerpasang();
        if (!hasil.sukses) throw new Error(hasil.pesan);
        return { jenis: 'terpasang', aplikasi: hasil.aplikasi, temuan: hasil.temuan, pesan: hasil.pesan } as DataPusat;
      }
      case 'kesehatan': {
        const hasil = await host.periksaKesehatan();
        if (!hasil.sukses) throw new Error(hasil.pesan);
        return { jenis: 'kesehatan', aplikasi: hasil.aplikasi, temuan: hasil.temuan, pesan: hasil.pesan } as DataPusat;
      }
      case 'riwayat': {
        const daftar = await host.bacaAplikasiTerpasang();
        if (!daftar.sukses) throw new Error(daftar.pesan);
        if (!daftar.aplikasi.length) return { jenis: 'riwayat', riwayat: [], pesan: 'Belum ada aplikasi terpasang.' } as DataPusat;
        const hasil = await host.bacaRiwayatVersi(daftar.aplikasi[0].id);
        if (!hasil.sukses) throw new Error(hasil.pesan);
        return { jenis: 'riwayat', riwayat: hasil.riwayat, pesan: daftar.aplikasi.length > 1
          ? hasil.pesan + ' Ditampilkan untuk ' + daftar.aplikasi[0].nama + '.'
          : hasil.pesan } as DataPusat;
      }
    }
  }, []);

  useEffect(() => {
    const status = periksaAdapterHostNAS(window.nusantaraOS?.nas);
    setAdapter(status.adapter || null);
    setAlasanAdapter(status.alasan);
  }, []);

  useEffect(() => {
    if (!adapter) {
      setData(null);
      return;
    }
    let aktifEfek = true;
    setMemuat(true);
    setGalat('');
    muatData(adapter, aktif)
      .then(hasil => { if (aktifEfek) setData(hasil || null); })
      .catch(error => { if (aktifEfek) { setData(null); setGalat(error?.message || String(error)); } })
      .finally(() => { if (aktifEfek) setMemuat(false); });
    return () => { aktifEfek = false; };
  }, [adapter, aktif, penyegaran, muatData]);

  const dataKatalog = data?.jenis === 'katalog' ? data.paket : [];
  const paketTerfilter = useMemo(() => dataKatalog.filter(item =>
    (item.nama + ' ' + item.id + ' ' + item.versi).toLowerCase().includes(pencarian.toLowerCase())
  ), [dataKatalog, pencarian]);
  const IkonAktif = bagian.find(item => item.id === aktif)?.ikon || Store;

  return (
    <main className="mx-auto w-full max-w-7xl space-y-6 px-4 py-6 sm:px-6">
      <section className="overflow-hidden rounded-2xl border border-slate-800 bg-gradient-to-br from-slate-900 via-slate-900 to-amber-950/30 shadow-xl">
        <div className="flex flex-col gap-5 p-6 md:flex-row md:items-center md:justify-between">
          <div className="flex items-start gap-4">
            <div className="flex h-14 w-14 shrink-0 items-center justify-center rounded-2xl border border-amber-500/30 bg-amber-500/10 text-amber-300"><Store className="h-7 w-7" /></div>
            <div>
              <div className="flex flex-wrap items-center gap-2">
                <h1 className="text-2xl font-bold tracking-tight text-white">Pusat Aplikasi NUSANTARA</h1>
                <span className="rounded-full border border-amber-500/30 bg-amber-500/10 px-2.5 py-1 text-[10px] font-bold uppercase tracking-wider text-amber-300">NAS</span>
              </div>
              <p className="mt-1 max-w-2xl text-sm text-slate-400">Katalog, inventaris, kesehatan, dan riwayat aplikasi .NAS melalui layanan host perangkat.</p>
            </div>
          </div>
          <div className="flex items-center gap-2 rounded-xl border border-slate-700 bg-slate-950/60 px-3 py-2 text-xs text-slate-300">
            {adapter ? <CheckCircle2 className="h-4 w-4 text-emerald-400" /> : <AlertCircle className="h-4 w-4 text-amber-400" />}
            <span>{adapter ? 'Host tersambung · ' + adapter.platform : alasanAdapter}</span>
          </div>
        </div>
        <div className="grid grid-cols-2 gap-px border-t border-slate-800 bg-slate-800 md:grid-cols-4">
          {[
            { label: 'Katalog .NAS', value: data?.jenis === 'katalog' ? String(data.paket.length) + ' paket valid' : 'Baca saat dibuka', ikon: Archive },
            { label: 'Aplikasi', value: data?.jenis === 'terpasang' ? String(data.aplikasi.length) + ' terpasang' : 'Baca saat dibuka', ikon: Package },
            { label: 'Integritas', value: data?.jenis === 'kesehatan' ? String(data.aplikasi.filter(x => x.sehat).length) + ' sehat' : 'Audit sesuai permintaan', ikon: FileCheck2 },
            { label: 'Riwayat', value: data?.jenis === 'riwayat' ? String(data.riwayat.length) + ' snapshot' : 'Baca saat dibuka', ikon: History },
          ].map(item => { const Ikon = item.ikon; return <div key={item.label} className="bg-slate-950/50 p-4"><div className="flex items-center gap-2 text-xs text-slate-500"><Ikon className="h-4 w-4" />{item.label}</div><p className="mt-2 text-sm font-semibold text-slate-200">{item.value}</p></div>; })}
        </div>
      </section>

      <section className="grid gap-5 lg:grid-cols-[240px_minmax(0,1fr)]">
        <nav aria-label="Bagian Pusat Aplikasi" className="flex gap-2 overflow-x-auto rounded-2xl border border-slate-800 bg-slate-900 p-2 lg:flex-col">
          {bagian.map(item => { const Ikon = item.ikon; const dipilih = aktif === item.id; return (
            <button key={item.id} type="button" onClick={() => setAktif(item.id)} aria-current={dipilih ? 'page' : undefined}
              className={`flex shrink-0 items-center gap-3 rounded-xl px-3 py-3 text-left text-sm font-medium transition-colors ${dipilih ? 'bg-amber-500/10 text-amber-200 ring-1 ring-inset ring-amber-500/30' : 'text-slate-400 hover:bg-slate-800 hover:text-white'}`}>
              <Ikon className="h-4 w-4" />{item.label}
            </button>
          ); })}
        </nav>

        <div className="min-w-0 space-y-4">
          <div className="flex flex-col gap-3 sm:flex-row sm:items-end sm:justify-between">
            <div><h2 className="text-xl font-bold text-white">{bagian.find(x => x.id === aktif)?.label}</h2><p className="mt-1 text-sm text-slate-400">Data dibaca dari adapter host; operasi tulis belum dibuka melalui antarmuka ini.</p></div>
            <div className="flex gap-2">
              {aktif === 'katalog' && <label className="relative block w-full sm:max-w-xs"><Search className="pointer-events-none absolute left-3 top-1/2 h-4 w-4 -translate-y-1/2 text-slate-500" /><input value={pencarian} onChange={event => setPencarian(event.target.value)} placeholder="Cari aplikasi…" aria-label="Cari aplikasi" className="w-full rounded-xl border border-slate-700 bg-slate-950 py-2.5 pl-9 pr-3 text-sm text-white outline-none placeholder:text-slate-600 focus:border-amber-500/60" /></label>}
              <button type="button" onClick={() => setPenyegaran(x => x + 1)} disabled={!adapter || memuat} className="inline-flex items-center gap-2 rounded-xl border border-slate-700 bg-slate-900 px-3 py-2 text-sm text-slate-200 hover:bg-slate-800 disabled:opacity-40"><RefreshCw className={`h-4 w-4 ${memuat ? 'animate-spin' : ''}`} />Segarkan</button>
            </div>
          </div>

          {!adapter && <div className="rounded-2xl border border-amber-500/20 bg-slate-900 p-6 text-sm text-slate-300"><AlertCircle className="mb-3 h-6 w-6 text-amber-400" /><h3 className="font-semibold text-white">Host belum tersambung</h3><p className="mt-2 text-slate-400">{alasanAdapter} Host NUSANTARA OS perlu mendaftarkan adapter kontrak versi 1 pada window.nusantaraOS.nas.</p></div>}
          {adapter && memuat && <div role="status" className="rounded-2xl border border-slate-800 bg-slate-900 p-6 text-sm text-slate-400">Membaca data aplikasi dari host…</div>}
          {adapter && galat && <div role="alert" className="rounded-2xl border border-rose-500/30 bg-rose-950/20 p-5 text-sm text-rose-200"><AlertCircle className="mb-2 h-5 w-5" />{galat}</div>}

          {adapter && !memuat && !galat && data?.jenis === 'katalog' && <div className="space-y-3">
            {paketTerfilter.map(item => <article key={item.id + '@' + item.versi} className="rounded-xl border border-slate-800 bg-slate-900 p-4">
              <div className="flex flex-col gap-3 sm:flex-row sm:items-start sm:justify-between"><div><h3 className="font-semibold text-white">{item.nama}</h3><p className="mt-1 text-xs text-slate-400">{item.id} · versi {item.versi}</p></div><span className="rounded-lg border border-slate-700 px-2 py-1 text-xs text-slate-300">{item.target}</span></div>
              <div className="mt-3 flex flex-wrap gap-2 text-xs text-slate-400"><span>{ukuran(item.ukuranByte)}</span><span>· ABI {item.abi || 'tidak ditentukan'}</span><span>· {item.ditandatangani ? 'Tanda tangan valid' : 'Belum ditandatangani'}</span><span>· {item.tepercaya ? 'Penerbit tepercaya' : 'Belum dipercaya'}</span></div>
              <p className="mt-2 text-xs text-slate-500">Izin: {item.izin.length ? item.izin.join(', ') : 'tidak meminta izin'}</p>
            </article>)}
            {!paketTerfilter.length && <p className="rounded-xl border border-slate-800 bg-slate-900 p-6 text-sm text-slate-400">Tidak ada paket yang cocok dengan pencarian.</p>}
            {data.temuan.length > 0 && <Temuan items={data.temuan} />}
          </div>}

          {adapter && !memuat && !galat && data?.jenis === 'terpasang' && <div className="space-y-3">
            {data.aplikasi.map(item => <article key={item.id} className="rounded-xl border border-slate-800 bg-slate-900 p-4"><div className="flex flex-wrap items-center justify-between gap-2"><div><h3 className="font-semibold text-white">{item.nama}</h3><p className="mt-1 text-xs text-slate-400">{item.id} · {item.versi}</p></div><span className="rounded-lg border border-slate-700 px-2 py-1 text-xs text-slate-300">{item.target}</span></div><p className="mt-3 text-xs text-slate-500">ABI: {item.abi || 'tidak ditentukan'} · Izin: {item.izin.join(', ') || 'tidak ada'}</p></article>)}
            {!data.aplikasi.length && <p className="rounded-xl border border-slate-800 bg-slate-900 p-6 text-sm text-slate-400">Belum ada aplikasi .NAS terpasang.</p>}
            {data.temuan.length > 0 && <Temuan items={data.temuan} />}
          </div>}

          {adapter && !memuat && !galat && data?.jenis === 'kesehatan' && <div className="space-y-3">
            {data.aplikasi.map(item => <article key={item.id} className="rounded-xl border border-slate-800 bg-slate-900 p-4"><div className="flex items-center justify-between gap-2"><div><h3 className="font-semibold text-white">{item.nama}</h3><p className="mt-1 text-xs text-slate-400">{item.id} · {item.versi}</p></div><span className={`rounded-lg border px-2 py-1 text-xs ${item.sehat ? 'border-emerald-500/30 text-emerald-300' : 'border-rose-500/30 text-rose-300'}`}>{item.sehat ? 'Sehat' : 'Perlu perhatian'}</span></div><p className="mt-2 text-xs text-slate-400">{item.jumlahBerkasDiperiksa} berkas diperiksa · Cadangan: {item.versiCadangan.join(', ') || 'tidak ada'}</p>{item.temuan.length > 0 && <Temuan items={item.temuan} />}</article>)}
            {!data.aplikasi.length && <p className="rounded-xl border border-slate-800 bg-slate-900 p-6 text-sm text-slate-400">Belum ada aplikasi untuk diperiksa.</p>}
            {data.temuan.length > 0 && <Temuan items={data.temuan} />}
          </div>}

          {adapter && !memuat && !galat && data?.jenis === 'riwayat' && <div className="space-y-3">
            {data.riwayat.map(item => <article key={item.id + '@' + item.versi} className="flex items-center justify-between gap-3 rounded-xl border border-slate-800 bg-slate-900 p-4"><div><h3 className="font-semibold text-white">{item.nama} · {item.versi}</h3><p className="mt-1 text-xs text-slate-400">{ukuran(item.ukuranByte)} · {item.arsip}</p></div><span className="rounded-lg border border-slate-700 px-2 py-1 text-xs text-slate-300">Snapshot</span></article>)}
            {!data.riwayat.length && <p className="rounded-xl border border-slate-800 bg-slate-900 p-6 text-sm text-slate-400">Belum ada snapshot versi.</p>}
          </div>}
          {data && !memuat && <p className="text-xs text-slate-500">{data.pesan}</p>}
        </div>
      </section>
      <p className="text-xs leading-5 text-slate-500">Batas keamanan: adapter versi 1 hanya menyediakan pembacaan katalog, inventaris, audit, dan riwayat. Pemasangan, penghapusan, pembaruan, pemulihan, dan eksekusi tetap harus melewati layanan host dengan konfirmasi dan kebijakan izin tersendiri.</p>
    </main>
  );
}

function Temuan({ items }: { items: string[] }) {
  return <div className="rounded-xl border border-amber-500/20 bg-amber-950/10 p-4"><div className="mb-2 flex items-center gap-2 text-sm font-semibold text-amber-300"><AlertCircle className="h-4 w-4" />Temuan pemeriksaan ({items.length})</div><ul className="list-disc space-y-1 pl-5 text-xs text-slate-400">{items.map((item, index) => <li key={index}>{item}</li>)}</ul></div>;
}
