import assert from 'node:assert/strict';
import { buatKonfirmasiPemulihanArsipAuditOS, type JalankanDialogNAS } from '../../src/host/paket/audit-paket-nas-native-confirmation-os';

const detail = {
  nama: 'audit-0123456789abcdef01234567.nas-archive.json',
  sha256: 'b'.repeat(64), ukuranByte: 8192, terenkripsi: false,
};
let executable = '';
let args: string[] = [];
const runner: JalankanDialogNAS = async (file, argv) => {
  executable = file; args = argv;
  if (file === 'zenity') return { stdout: '' };
  if (file === 'osascript') return { stdout: 'button returned:Pulihkan arsip\n' };
  return { stdout: 'SETUJU\n' };
};
assert.equal(await buatKonfirmasiPemulihanArsipAuditOS({ platform: 'linux', jalankan: runner })(detail), true);
assert.equal(executable, 'zenity');
assert.ok(args.some(arg => arg.includes(detail.sha256)));
assert.ok(args.some(arg => arg.includes('Batal')));
assert.equal(await buatKonfirmasiPemulihanArsipAuditOS({ platform: 'darwin', jalankan: runner })(detail), true);
assert.equal(executable, 'osascript');
assert.ok(args[1].includes(detail.nama));
assert.equal(await buatKonfirmasiPemulihanArsipAuditOS({ platform: 'win32', jalankan: runner })(detail), true);
assert.equal(executable, 'powershell.exe');
assert.ok(args.includes('-EncodedCommand'));

const batal: JalankanDialogNAS = async () => { throw new Error('pengguna batal atau dialog tidak tersedia'); };
for (const platform of ['linux','darwin','win32'] as const) {
  assert.equal(await buatKonfirmasiPemulihanArsipAuditOS({ platform, jalankan: batal })(detail), false);
}
assert.equal(await buatKonfirmasiPemulihanArsipAuditOS({ platform: 'linux', jalankan: runner })({ ...detail, sha256: 'invalid' }), false);
console.log('Fase 372: 8 pemeriksaan adapter dialog OS lulus.');
