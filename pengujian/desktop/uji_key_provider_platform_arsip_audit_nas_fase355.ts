import assert from 'node:assert/strict';
import { buatProviderKunciArsipAuditLintasPlatform } from '../../src/host/paket/audit-paket-nas-key-provider-platform';

async function utama() {
  const unsupported = buatProviderKunciArsipAuditLintasPlatform({ platform: 'freebsd' });
  assert.equal(unsupported.statusKonfigurasi, 'tidak_didukung');
  assert.equal(unsupported.penyedia, null);
  assert.equal(await unsupported.periksaKesiapan(), 'tidak_didukung');

  const noWindows = buatProviderKunciArsipAuditLintasPlatform({ platform: 'win32' });
  assert.equal(noWindows.statusKonfigurasi, 'binding_tidak_tersedia');
  assert.equal(await noWindows.periksaKesiapan(), 'binding_tidak_tersedia');
  const noMac = buatProviderKunciArsipAuditLintasPlatform({ platform: 'darwin' });
  assert.equal(noMac.statusKonfigurasi, 'binding_tidak_tersedia');
  assert.equal(await noMac.periksaKesiapan(), 'binding_tidak_tersedia');

  const records = new Map<string, Uint8Array>();
  const native = {
    async baca(target: string) {
      const data = records.get(target);
      return data ? { jenis: 'generic' as const, blob: new Uint8Array(data) } : null;
    },
    async tulis(target: string, data: Uint8Array) { records.set(target, new Uint8Array(data)); },
  };
  await native.tulis('NusantaraOS/NASAudit/key/active-1', new Uint8Array(32).fill(5));
  await native.tulis('NusantaraOS/NASAudit/active', new TextEncoder().encode('active-1'));
  const configured = buatProviderKunciArsipAuditLintasPlatform({ platform: 'win32', windows: { native } });
  assert.equal(configured.statusKonfigurasi, 'siap');
  assert.equal(await configured.periksaKesiapan(), 'siap');

  const unavailable = buatProviderKunciArsipAuditLintasPlatform({
    platform: 'win32',
    windows: { native: { async baca() { throw new Error('detail rahasia'); }, async tulis() {} } },
  });
  assert.equal(await unavailable.periksaKesiapan(), 'keychain_tidak_dapat_diakses');

  const malformed = buatProviderKunciArsipAuditLintasPlatform({
    platform: 'win32',
    windows: { native: {
      async baca(target: string) {
        if (target.endsWith('/active')) return { jenis: 'generic' as const, blob: new TextEncoder().encode('bad') };
        return { jenis: 'generic' as const, blob: new Uint8Array(31) };
      },
      async tulis() {},
    } },
  });
  assert.equal(await malformed.periksaKesiapan(), 'keychain_tidak_dapat_diakses');

  const linux = buatProviderKunciArsipAuditLintasPlatform({
    platform: 'linux', linux: { jalankan: () => ({ status: 1, stdout: '' }) },
  });
  assert.equal(linux.statusKonfigurasi, 'siap');
  assert.equal(await linux.periksaKesiapan(), 'keychain_tidak_dapat_diakses');

  console.log('Fase 355: 10 pemeriksaan pemilihan dan kesiapan provider lintas platform lulus.');
}
void utama().catch(error => { console.error(error); process.exitCode = 1; });
