import assert from 'node:assert/strict';
import {
  buatPenyimpananRahasiaMacOSKeychain,
  buatProviderKunciArsipAuditMacOS,
  simpanKunciArsipAuditMacOS,
  type MacOSKeychainNative,
} from '../../src/host/paket/audit-paket-nas-keychain-macos';

const key = new Uint8Array(32).fill(9);
const records = new Map<string, Uint8Array>();
const writes: Array<{ service: string; account: string; akses: string }> = [];
const native: MacOSKeychainNative = {
  async baca(service, account) {
    const value = records.get(service + ':' + account);
    return value ? { kelas: 'generic-password', data: new Uint8Array(value) } : null;
  },
  async tulis(service, account, data, akses) {
    writes.push({ service, account, akses });
    records.set(service + ':' + account, new Uint8Array(data));
  },
};

async function main() {
  assert.throws(() => buatPenyimpananRahasiaMacOSKeychain({ native, platform: 'linux' }),
    /hanya tersedia pada macOS/);
  const store = buatPenyimpananRahasiaMacOSKeychain({ native, platform: 'darwin' });
  await assert.rejects(() => store.ambilKunciAktif(), /Penunjuk kunci aktif tidak ditemukan/);

  await simpanKunciArsipAuditMacOS({ native, platform: 'darwin' }, 'key-354', key, true);
  const active = await store.ambilKunciAktif();
  assert.equal(active.id, 'key-354');
  assert.deepEqual(active.kunci, key);
  assert.equal(writes[0].service, 'com.nusantara.os.nas-audit');
  assert.equal(writes[0].akses, 'when-unlocked-this-device-only');

  const provider = buatProviderKunciArsipAuditMacOS({ native, platform: 'darwin' });
  assert.deepEqual((await provider('key-354')).kunci, key);
  await assert.rejects(() => provider('missing'), /tidak ditemukan/);
  await assert.rejects(() => store.ambilKunci('../bad'), /ID kunci/);

  records.set('com.nusantara.os.nas-audit:key/short', new Uint8Array([1, 2]));
  await assert.rejects(() => store.ambilKunci('short'), /tepat 32 byte/);
  records.set('com.nusantara.os.nas-audit:key/large', new Uint8Array(2561));
  await assert.rejects(() => store.ambilKunci('large'), /ukuran yang tidak valid/);

  const wrongNative = {
    async baca() { return { kelas: 'internet-password' as 'generic-password', data: new Uint8Array(32) }; },
    async tulis() {},
  };
  const wrongStore = buatPenyimpananRahasiaMacOSKeychain({
    native: wrongNative as unknown as MacOSKeychainNative, platform: 'darwin',
  });
  await assert.rejects(() => wrongStore.ambilKunci('bad'), /Kelas item/);

  await assert.rejects(() => simpanKunciArsipAuditMacOS(
    { native, platform: 'darwin' }, 'bad', new Uint8Array(31),
  ), /material kunci AES-256/);

  await simpanKunciArsipAuditMacOS({
    native, platform: 'darwin', akses: 'after-first-unlock-this-device-only',
  }, 'key-354b', key, true);
  assert.equal(writes.at(-1)?.akses, 'after-first-unlock-this-device-only');
  assert.equal(writes.at(-1)?.account, 'active');
  console.log('Fase 354: 13 pemeriksaan kontrak macOS Keychain lulus.');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
