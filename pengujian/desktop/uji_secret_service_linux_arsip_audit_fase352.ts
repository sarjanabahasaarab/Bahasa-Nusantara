import assert from 'node:assert/strict';
import { buatPenyimpananRahasiaLinuxSecretService, type HasilPerintahSecretTool } from '../../src/host/paket/audit-paket-nas-secret-service-linux';

async function utama() {
  const raw = Buffer.alloc(32, 42);
  const encoded = raw.toString('base64');
  const calls: string[][] = [];
  const run = (args: string[]): HasilPerintahSecretTool => {
    calls.push([...args]);
    if (args[0] !== 'lookup') return { status: 1, stdout: '' };
    if (args.includes('nas-audit-active')) return { status: 0, stdout: 'audit-v3\n' };
    if (args.includes('nas-audit-key') && args.includes('audit-v3')) return { status: 0, stdout: encoded + '\n' };
    if (args.includes('missing')) return { status: 1, stdout: '' };
    if (args.includes('malformed')) return { status: 0, stdout: 'bukan-base64' };
    if (args.includes('short')) return { status: 0, stdout: Buffer.alloc(16).toString('base64') };
    return { status: 0, stdout: '' };
  };
  const store = buatPenyimpananRahasiaLinuxSecretService({ platform: 'linux', jalankan: run });
  const active = await store.ambilKunciAktif();
  assert.equal(active.id, 'audit-v3');
  assert.deepEqual(Buffer.from(active.kunci), raw);
  assert.equal(calls.length, 2);
  assert.deepEqual(calls[0], ['lookup','application','nusantara-os','purpose','nas-audit-active']);
  assert.deepEqual(calls[1], ['lookup','application','nusantara-os','purpose','nas-audit-key','key-id','audit-v3']);
  assert.ok(!calls.flat().includes(encoded), 'Rahasia tidak boleh menjadi argumen proses.');
  assert.equal(await store.ambilKunci('missing'), null);
  await assert.rejects(() => store.ambilKunci('../bad'), /ID kunci/);
  const bad = buatPenyimpananRahasiaLinuxSecretService({ platform:'linux', jalankan: args =>
    ({status:0,stdout: args.includes('nas-audit-active') ? 'malformed' : 'bukan-base64'}) });
  await assert.rejects(() => bad.ambilKunciAktif(), /Base64/);
  const short = buatPenyimpananRahasiaLinuxSecretService({ platform:'linux', jalankan: args =>
    ({status:0,stdout: args.includes('nas-audit-active') ? 'short' : Buffer.alloc(16).toString('base64')}) });
  await assert.rejects(() => short.ambilKunci('short'), /32-byte/);
  const unavailable = buatPenyimpananRahasiaLinuxSecretService({ platform:'linux', jalankan: () =>
    ({status:127,stdout:'',stderr:'detail rahasia'}) });
  await assert.rejects(() => unavailable.ambilKunciAktif(), /tidak tersedia/);
  const failed = buatPenyimpananRahasiaLinuxSecretService({ platform:'linux', jalankan: () =>
    ({status:null,stdout:'',error:new Error('timeout')}) });
  await assert.rejects(() => failed.ambilKunciAktif(), /tidak tersedia/);
  assert.throws(() => buatPenyimpananRahasiaLinuxSecretService({platform:'win32'}), /hanya tersedia pada Linux/);
  assert.throws(() => buatPenyimpananRahasiaLinuxSecretService({platform:'linux',perintah:'secret-tool;evil'}), /executable/);
  assert.throws(() => buatPenyimpananRahasiaLinuxSecretService({platform:'linux',batasWaktuMs:99999}), /Batas waktu/);
  console.log('Fase 352: 12 pemeriksaan adapter Linux Secret Service lulus.');
}
void utama();
