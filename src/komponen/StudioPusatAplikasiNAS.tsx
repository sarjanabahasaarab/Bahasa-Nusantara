/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Antarmuka Pusat Aplikasi NAS.
 * Lapisan ini sengaja tidak berpura-pura memasang paket: konektor filesystem
 * dan pemanggil API katalog harus disediakan oleh host runtime OS.
 */
import React, { useMemo, useState } from 'react';
import {
  AlertCircle,
  Archive,
  CheckCircle2,
  Clock3,
  Download,
  FileCheck2,
  HardDrive,
  History,
  Package,
  RefreshCw,
  Search,
  ShieldCheck,
  Store,
} from 'lucide-react';

type BagianPusat = 'katalog' | 'terpasang' | 'kesehatan' | 'riwayat';

const bagian: Array<{ id: BagianPusat; label: string; ikon: React.ComponentType<{ className?: string }> }> = [
  { id: 'katalog', label: 'Katalog', ikon: Store },
  { id: 'terpasang', label: 'Terpasang', ikon: Package },
  { id: 'kesehatan', label: 'Kesehatan', ikon: ShieldCheck },
  { id: 'riwayat', label: 'Riwayat versi', ikon: History },
];

export default function StudioPusatAplikasiNAS() {
  const [aktif, setAktif] = useState<BagianPusat>('katalog');
  const [pencarian, setPencarian] = useState('');
  const [direktori, setDirektori] = useState('');

  const statusBagian = useMemo(() => {
    switch (aktif) {
      case 'katalog':
        return {
          judul: 'Katalog aplikasi',
          uraian: 'Temukan paket aplikasi NUSANTARA dengan format .NAS.',
          ikon: Store,
          status: 'Menunggu koneksi katalog',
          detail: 'API daftarKatalogNAS sudah tersedia di sisi paket. Antarmuka web ini belum memperoleh akses aman ke direktori katalog milik host OS.',
        };
      case 'terpasang':
        return {
          judul: 'Aplikasi terpasang',
          uraian: 'Kelola aplikasi yang sudah dipasang pada perangkat.',
          ikon: Package,
          status: 'Menunggu koneksi pengelola aplikasi',
          detail: 'Data aplikasi harus dibaca langsung dari direktori instalasi NUSANTARA OS, bukan dari data contoh di browser.',
        };
      case 'kesehatan':
        return {
          judul: 'Pemeriksaan kesehatan',
          uraian: 'Periksa integritas berkas dan kesiapan cadangan versi.',
          ikon: ShieldCheck,
          status: 'API tersedia — host belum tersambung',
          detail: 'API pemeriksaan kesehatan dan integritas NAS tersedia. Hasil nyata baru dapat ditampilkan setelah host mengirim direktori aplikasi yang diizinkan.',
        };
      default:
        return {
          judul: 'Riwayat versi',
          uraian: 'Lihat cadangan lokal dan pulihkan versi aplikasi sebelumnya.',
          ikon: History,
          status: 'Menunggu koneksi riwayat versi',
          detail: 'Riwayat versi disimpan pada perangkat. Antarmuka ini belum diberi akses untuk membaca atau memulihkan arsip tersebut.',
        };
    }
  }, [aktif]);

  const IkonStatus = statusBagian.ikon;

  return (
    <main className="mx-auto w-full max-w-7xl space-y-6 px-4 py-6 sm:px-6">
      <section className="overflow-hidden rounded-2xl border border-slate-800 bg-gradient-to-br from-slate-900 via-slate-900 to-amber-950/30 shadow-xl">
        <div className="flex flex-col gap-5 p-6 md:flex-row md:items-center md:justify-between">
          <div className="flex items-start gap-4">
            <div className="flex h-14 w-14 shrink-0 items-center justify-center rounded-2xl border border-amber-500/30 bg-amber-500/10 text-amber-300">
              <Store className="h-7 w-7" />
            </div>
            <div>
              <div className="flex flex-wrap items-center gap-2">
                <h1 className="text-2xl font-bold tracking-tight text-white">Pusat Aplikasi NUSANTARA</h1>
                <span className="rounded-full border border-amber-500/30 bg-amber-500/10 px-2.5 py-1 text-[10px] font-bold uppercase tracking-wider text-amber-300">NAS</span>
              </div>
              <p className="mt-1 max-w-2xl text-sm text-slate-400">
                Pusat pengelolaan aplikasi NUSANTARA OS untuk paket .NAS, pemeriksaan keamanan, pembaruan, dan pemulihan versi.
              </p>
            </div>
          </div>
          <div className="flex items-center gap-2 rounded-xl border border-slate-700 bg-slate-950/60 px-3 py-2 text-xs text-slate-300">
            <AlertCircle className="h-4 w-4 text-amber-400" />
            <span>Antarmuka awal — konektor host belum aktif</span>
          </div>
        </div>
        <div className="grid grid-cols-2 gap-px border-t border-slate-800 bg-slate-800 md:grid-cols-4">
          {[
            { label: 'Paket katalog', value: 'Belum tersambung', ikon: Archive },
            { label: 'Aplikasi terpasang', value: 'Belum tersambung', ikon: Package },
            { label: 'Integritas', value: 'API tersedia', ikon: FileCheck2 },
            { label: 'Cadangan versi', value: 'API tersedia', ikon: History },
          ].map(item => {
            const Ikon = item.ikon;
            return (
              <div key={item.label} className="bg-slate-950/50 p-4">
                <div className="flex items-center gap-2 text-xs text-slate-500"><Ikon className="h-4 w-4" />{item.label}</div>
                <p className="mt-2 text-sm font-semibold text-slate-200">{item.value}</p>
              </div>
            );
          })}
        </div>
      </section>

      <section className="grid gap-5 lg:grid-cols-[240px_minmax(0,1fr)]">
        <nav aria-label="Bagian Pusat Aplikasi" className="flex gap-2 overflow-x-auto rounded-2xl border border-slate-800 bg-slate-900 p-2 lg:flex-col">
          {bagian.map(item => {
            const Ikon = item.ikon;
            const dipilih = aktif === item.id;
            return (
              <button
                key={item.id}
                type="button"
                onClick={() => setAktif(item.id)}
                aria-current={dipilih ? 'page' : undefined}
                className={`flex shrink-0 items-center gap-3 rounded-xl px-3 py-3 text-left text-sm font-medium transition-colors ${dipilih ? 'bg-amber-500/10 text-amber-200 ring-1 ring-inset ring-amber-500/30' : 'text-slate-400 hover:bg-slate-800 hover:text-white'}`}
              >
                <Ikon className="h-4 w-4" />
                {item.label}
              </button>
            );
          })}
        </nav>

        <div className="min-w-0 space-y-4">
          <div className="flex flex-col gap-3 sm:flex-row sm:items-end sm:justify-between">
            <div>
              <h2 className="text-xl font-bold text-white">{statusBagian.judul}</h2>
              <p className="mt-1 text-sm text-slate-400">{statusBagian.uraian}</p>
            </div>
            {aktif === 'katalog' && (
              <label className="relative block w-full sm:max-w-xs">
                <Search className="pointer-events-none absolute left-3 top-1/2 h-4 w-4 -translate-y-1/2 text-slate-500" />
                <input
                  value={pencarian}
                  onChange={event => setPencarian(event.target.value)}
                  placeholder="Cari aplikasi (setelah tersambung)"
                  aria-label="Cari aplikasi"
                  className="w-full rounded-xl border border-slate-700 bg-slate-950 py-2.5 pl-9 pr-3 text-sm text-white outline-none placeholder:text-slate-600 focus:border-amber-500/60"
                />
              </label>
            )}
          </div>

          <div className="rounded-2xl border border-slate-800 bg-slate-900/80 p-6 sm:p-8">
            <div className="mx-auto flex max-w-xl flex-col items-center text-center">
              <div className="flex h-16 w-16 items-center justify-center rounded-2xl border border-slate-700 bg-slate-950 text-amber-300">
                <IkonStatus className="h-8 w-8" />
              </div>
              <span className="mt-4 rounded-full border border-amber-500/30 bg-amber-500/10 px-3 py-1 text-xs font-semibold text-amber-300">{statusBagian.status}</span>
              <h3 className="mt-4 text-lg font-semibold text-white">Belum ada data perangkat yang dihubungkan</h3>
              <p className="mt-2 text-sm leading-6 text-slate-400">{statusBagian.detail}</p>
              {aktif === 'katalog' && pencarian.trim() && (
                <p className="mt-3 text-xs text-slate-500">Pencarian “{pencarian.trim()}” akan diterapkan setelah katalog nyata terhubung.</p>
              )}
              <div className="mt-6 grid w-full gap-3 text-left sm:grid-cols-2">
                <div className="rounded-xl border border-slate-800 bg-slate-950/70 p-4">
                  <div className="flex items-center gap-2 text-sm font-semibold text-slate-200"><CheckCircle2 className="h-4 w-4 text-emerald-400" />Sudah tersedia</div>
                  <p className="mt-2 text-xs leading-5 text-slate-500">Validasi arsip NAS, pemeriksaan integritas, inventaris aplikasi, serta riwayat dan pemulihan versi melalui API paket.</p>
                </div>
                <div className="rounded-xl border border-slate-800 bg-slate-950/70 p-4">
                  <div className="flex items-center gap-2 text-sm font-semibold text-slate-200"><Clock3 className="h-4 w-4 text-amber-400" />Pekerjaan lanjutan</div>
                  <p className="mt-2 text-xs leading-5 text-slate-500">Adapter host untuk akses direktori, pemanggilan API secara aman, alur konfirmasi pemasangan, dan pembaruan UI setelah operasi.</p>
                </div>
              </div>
              <div className="mt-6 flex flex-wrap justify-center gap-2">
                <span className="inline-flex items-center gap-2 rounded-lg border border-slate-800 bg-slate-950 px-3 py-2 text-xs text-slate-400"><HardDrive className="h-4 w-4" />Paket lokal .NAS</span>
                <span className="inline-flex items-center gap-2 rounded-lg border border-slate-800 bg-slate-950 px-3 py-2 text-xs text-slate-400"><ShieldCheck className="h-4 w-4" />Validasi keamanan</span>
                <span className="inline-flex items-center gap-2 rounded-lg border border-slate-800 bg-slate-950 px-3 py-2 text-xs text-slate-400"><RefreshCw className="h-4 w-4" />Pembaruan &amp; pemulihan</span>
                <span className="inline-flex items-center gap-2 rounded-lg border border-slate-800 bg-slate-950 px-3 py-2 text-xs text-slate-400"><Download className="h-4 w-4" />Pemasangan terkontrol</span>
              </div>
            </div>
          </div>
          <p className="text-xs leading-5 text-slate-500">
            Catatan keamanan: tampilan ini tidak memuat, memasang, atau menjalankan paket. Paket hanya boleh dipasang oleh layanan host NUSANTARA OS setelah validasi target, ABI, tanda tangan penerbit, izin, dan integritas selesai.
          </p>
        </div>
      </section>
    </main>
  );
}
