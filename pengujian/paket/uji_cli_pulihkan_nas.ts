/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Uji integrasi perintah pemulihan paket NAS pada CLI.
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { NusantaraCLI } from '../../src/paket/cli';

const sementara = fs.mkdtempSync(path.join(os.tmpdir(), 'uji-cli-pulihkan-nas-'));
const keluaran: string[] = [];
const galat: string[] = [];
const cli = new NusantaraCLI({ log: pesan => keluaran.push(pesan), error: pesan => galat.push(pesan) });

function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
}

try {
  const direktori = path.join(sementara, 'aplikasi-belum-terpasang');
  fs.mkdirSync(direktori, { recursive: true });

  const tanpaJurnal = cli.eksekusi(['aplikasi', 'pulihkan', direktori]);
  pastikan(tanpaJurnal === 0, 'Perintah pulihkan harus berhasil ketika tidak ada transaksi tertunda.');
  pastikan(keluaran.length > 0, 'CLI harus memberikan hasil pemulihan yang dapat dibaca.');

  const aliasRecovery = cli.eksekusi(['aplikasi', 'recovery', direktori]);
  pastikan(aliasRecovery === 0, 'Alias recovery harus menjalankan pemulihan NAS.');

  const aliasRestore = cli.eksekusi(['aplikasi', 'restore', direktori]);
  pastikan(aliasRestore === 0, 'Alias restore harus menjalankan pemulihan NAS.');

  const tanpaArgumen = cli.eksekusi(['aplikasi', 'pulihkan']);
  pastikan(tanpaArgumen === 2, 'Perintah pulihkan tanpa direktori harus mengembalikan kode argumen 2.');
  pastikan(galat.some(p => p.includes('nusantara aplikasi pulihkan')), 'Kesalahan argumen harus menampilkan petunjuk penggunaan.');

  console.log('[NAS CLI] 5 pemeriksaan integrasi lulus.');
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
