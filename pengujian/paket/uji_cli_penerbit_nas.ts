/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Uji integrasi administrasi trust store penerbit NAS melalui CLI.
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { NusantaraCLI } from '../../src/paket/cli';
import { buatKunciPenerbitNAS, buatPernyataanRotasiKunciNAS } from '../../src/paket/nas-signature';
import { bacaTrustStoreNAS } from '../../src/paket/nas-trust-store';

const sementara = fs.mkdtempSync(path.join(os.tmpdir(), 'uji-cli-penerbit-nas-'));
const keluaran: string[] = [];
const galat: string[] = [];
const cli = new NusantaraCLI({ log: pesan => keluaran.push(pesan), error: pesan => galat.push(pesan) });
const lokasiStore = path.join(sementara, 'konfigurasi', 'trust-store.json');
const opsiStore = `--store=${lokasiStore}`;

function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
}

try {
  const kunciLama = buatKunciPenerbitNAS();
  const kunciBaru = buatKunciPenerbitNAS();
  const berkasPublik = path.join(sementara, 'penerbit.pem');
  fs.writeFileSync(berkasPublik, kunciLama.kunciPublikPEM, { mode: 0o600 });

  pastikan(cli.eksekusi(['penerbit', 'percaya', 'Penerbit Uji CLI', berkasPublik, opsiStore]) === 0,
    'CLI harus dapat mendaftarkan kunci penerbit secara eksplisit.');
  let store = bacaTrustStoreNAS(lokasiStore);
  pastikan(store.penerbit.length === 1 && store.penerbit[0].kunci[0].status === 'tepercaya',
    'Kunci awal harus tersimpan sebagai tepercaya.');

  keluaran.length = 0;
  pastikan(cli.eksekusi(['penerbit', 'daftar', opsiStore]) === 0,
    'CLI harus dapat menampilkan daftar penerbit.');
  pastikan(keluaran.some(pesan => pesan.includes('Penerbit Uji CLI')),
    'Daftar penerbit harus menampilkan identitas penerbit.');

  const pernyataan = buatPernyataanRotasiKunciNAS(
    'Penerbit Uji CLI', kunciLama, kunciBaru.kunciPublikPEM,
  );
  const berkasRotasi = path.join(sementara, 'rotasi.json');
  fs.writeFileSync(berkasRotasi, JSON.stringify(pernyataan));
  pastikan(cli.eksekusi(['penerbit', 'rotasi', berkasRotasi, opsiStore]) === 0,
    'CLI harus menerima pernyataan rotasi yang sah.');
  store = bacaTrustStoreNAS(lokasiStore);
  pastikan(store.penerbit[0].kunci.length === 2 &&
    store.penerbit[0].kunci.find(k => k.sidikJari === pernyataan.sidikJariKunciLama)?.status === 'dirotasi' &&
    store.penerbit[0].kunci.find(k => k.sidikJari === pernyataan.sidikJariKunciBaru)?.status === 'tepercaya',
    'Rotasi harus mempertahankan audit key lama dan mempercayai key baru.');

  pastikan(cli.eksekusi([
    'penerbit', 'cabut', 'Penerbit Uji CLI', pernyataan.sidikJariKunciBaru,
    'insiden uji', opsiStore,
  ]) === 0, 'CLI harus dapat mencabut kunci berdasarkan fingerprint.');
  store = bacaTrustStoreNAS(lokasiStore);
  pastikan(store.penerbit[0].kunci.find(k => k.sidikJari === pernyataan.sidikJariKunciBaru)?.status === 'dicabut',
    'Kunci baru harus berstatus dicabut setelah perintah cabut.');

  pastikan(cli.eksekusi(['penerbit', 'tidak-ada', opsiStore]) === 2,
    'Subperintah tidak dikenal harus menghasilkan kode penggunaan 2.');
  pastikan(galat.length > 0, 'CLI harus memberi pesan kesalahan yang dapat dibaca.');

  console.log('[NAS CLI PENERBIT] 10 pemeriksaan integrasi lulus.');
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
