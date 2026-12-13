import assert from 'node:assert/strict';
import {
  buatPenyimpananRahasiaWindowsCredentialManager,
  buatProviderKunciArsipAuditWindows,
  simpanKunciArsipAuditWindows,
  type WindowsCredentialManagerNative,
} from '../../src/host/paket/audit-paket-nas-credential-manager-windows';

const kunci = new Uint8Array(32).fill(7);
const item = new Map<string, Uint8Array>();
const panggilan: string[] = [];
const native: WindowsCredentialManagerNative = {
  async baca(target) {
    panggilan.push('baca:' + target);
    const value = item.get(target);
    return value ? { jenis: 'generic', blob: new Uint8Array(value) } : null;
  },
  async tulis(target, blob) {
    panggilan.push('tulis:' + target);
    item.set(target, new Uint8Array(blob));
  },
};

async function utama() {
  assert.throws(() => buatPenyimpananRahasiaWindowsCredentialManager({
    native, platform: 'linux',
  }), /hanya tersedia pada Windows/);

  const store = buatPenyimpananRahasiaWindowsCredentialManager({ native, platform: 'win32' });
  await assert.rejects(() => store.ambilKunciAktif(), /Penunjuk kunci aktif tidak ditemukan/);

  await simpanKunciArsipAuditWindows({ native, platform: 'win32' }, 'kunci-01', kunci, true);
  const loaded = await store.ambilKunciAktif();
  assert.equal(loaded.id, 'kunci-01');
  assert.deepEqual(loaded.kunci, kunci);

  const provider = buatProviderKunciArsipAuditWindows({ native, platform: 'win32' });
  const fromProvider = await provider('kunci-01');
  assert.deepEqual(fromProvider.kunci, kunci);
  await assert.rejects(() => provider('tidak-ada'), /tidak ditemukan/);
  await assert.rejects(() => store.ambilKunci('../invalid'), /ID kunci/);

  item.set('NusantaraOS/NASAudit/key/pendek', new Uint8Array([1, 2, 3]));
  await assert.rejects(() => store.ambilKunci('pendek'), /tepat 32 byte/);

  item.set('NusantaraOS/NASAudit/key/oversize', new Uint8Array(2561));
  await assert.rejects(() => store.ambilKunci('oversize'), /ukuran yang tidak valid/);

  const wrongType = {
    async baca() { return { jenis: 'domain' as 'generic', blob: new Uint8Array(32) }; },
    async tulis() {},
  };
  const wrongStore = buatPenyimpananRahasiaWindowsCredentialManager({
    native: wrongType as unknown as WindowsCredentialManagerNative, platform: 'win32',
  });
  await assert.rejects(() => wrongStore.ambilKunci('salah'), /Jenis kredensial/);

  await assert.rejects(() => simpanKunciArsipAuditWindows(
    { native, platform: 'win32' }, 'id', new Uint8Array(31),
  ), /material kunci AES-256/);
  assert.ok(panggilan.some(x => x.includes('key/kunci-01')));
  assert.ok(panggilan.some(x => x.endsWith('/active')));
  console.log('Fase 353: 13 pemeriksaan Windows Credential Manager lulus.');
}

utama().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
