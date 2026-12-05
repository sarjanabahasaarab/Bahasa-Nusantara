/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Pengujian endpoint pratinjau visual lokal melalui Vite.
 */
import { createServer } from 'vite';
import { pluginPratinjauVisual } from '../../src/visual-builder/vite-preview-plugin';

function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(`GAGAL: ${pesan}`);
  console.log(`LULUS: ${pesan}`);
}

async function utama(): Promise<void> {
  const server = await createServer({
    configFile: false,
    plugins: [pluginPratinjauVisual()],
    server: { host: '127.0.0.1', port: 0, strictPort: false },
    appType: 'custom',
    logLevel: 'silent',
  });

  try {
    await server.listen();
    const alamat = server.httpServer?.address();
    if (!alamat || typeof alamat === 'string') throw new Error('Alamat server Vite tidak tersedia.');
    const dasar = `http://127.0.0.1:${alamat.port}`;
    const proyek = {
      versi: 1,
      nama: 'UjiPratinjauStudio',
      komponen: [
        { id: 'judul', jenis: 'teks', judul: 'Judul', isi: 'Pratinjau dari Studio', lebar: 'penuh' },
        { id: 'aksi', jenis: 'tombol', judul: 'Aksi', isi: 'Tombol aktif', lebar: 'otomatis' },
      ],
    };

    const respons = await fetch(`${dasar}/__nusantara/visual-preview`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json', Origin: dasar },
      body: JSON.stringify(proyek),
    });
    const hasil = await respons.json() as { berhasil: boolean; url?: string; port?: number };
    pastikan(respons.ok && hasil.berhasil && !!hasil.url, 'Endpoint Vite membuat host pratinjau GUI');
    pastikan((hasil.port ?? 0) > 0, 'Host memilih port loopback yang tersedia');

    const halaman = await fetch(hasil.url!);
    const html = await halaman.text();
    pastikan(halaman.ok, 'URL pratinjau dapat dibuka melalui HTTP');
    pastikan(html.includes('Pratinjau dari Studio'), 'Halaman memuat teks dari proyek visual');
    pastikan(html.includes('Tombol aktif'), 'Halaman memuat tombol dari proyek visual');

    const ditolak = await fetch(`${dasar}/__nusantara/visual-preview`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json', Origin: 'https://contoh.invalid' },
      body: JSON.stringify(proyek),
    });
    pastikan(ditolak.status === 403, 'Permintaan lintas situs ditolak');
  } finally {
    await server.close();
  }
}

utama().catch(galat => {
  console.error(galat);
  process.exitCode = 1;
});
