import assert from 'node:assert/strict';
import { buatOtoritasKapabilitasKernelNASV1 } from '../../src/runtime/os/security/kernel-process-capability-authority';

const { kontrolKernel, pembaca } = buatOtoritasKapabilitasKernelNASV1();
const lama = Object.freeze({ pid: 77, generasi: 'generation-old-0001' });
const baru = Object.freeze({ pid: 77, generasi: 'generation-new-0002' });

assert.equal(kontrolKernel.daftarkanProses(lama), true);
assert.equal(kontrolKernel.berikan(lama, 'filesystem.read', '/dokumen'), true);
assert.equal(pembaca.memiliki(lama, 'filesystem.read', '/dokumen/catatan.txt'), true);
assert.equal(pembaca.memiliki(lama, 'filesystem.read', '/dokumen-lain/catatan.txt'), false);
assert.equal(kontrolKernel.berikan(lama, 'filesystem.read', '/dokumen'), false, 'grant duplikat ditolak');
assert.equal(kontrolKernel.daftarkanProses(baru), false, 'PID aktif tidak boleh didaftarkan dua kali');
assert.equal(kontrolKernel.akhiriProses(lama), true);
assert.equal(pembaca.memiliki(lama, 'filesystem.read', '/dokumen/catatan.txt'), false);
assert.equal(pembaca.aktif(lama), false);
assert.deepEqual(pembaca.daftar(lama), []);

assert.equal(kontrolKernel.daftarkanProses(baru), true, 'PID boleh dipakai ulang setelah proses lama berakhir');
assert.equal(pembaca.memiliki(baru, 'filesystem.read', '/dokumen/catatan.txt'), false,
  'proses baru tidak mewarisi grant generasi lama');
assert.equal(kontrolKernel.berikan(lama, 'filesystem.read', '/'), false,
  'generasi lama tidak dapat mengubah grant proses baru');
assert.equal(kontrolKernel.cabut(lama, 'filesystem.read', '/dokumen'), false);
assert.equal(kontrolKernel.berikan(baru, 'filesystem.write', '/data'), true);
assert.equal(kontrolKernel.cabut(baru, 'filesystem.write', '/data'), true);
assert.equal(pembaca.memiliki(baru, 'filesystem.write', '/data/file'), false);

assert.equal(kontrolKernel.berikan(baru, 'system.power', '/'), true);
assert.equal(kontrolKernel.akhiriProses(baru), true);
assert.deepEqual(pembaca.statistik(), { prosesAktif: 0, totalGrant: 0 });
assert.equal(kontrolKernel.daftarkanProses({ pid: -1, generasi: 'generation-invalid' }), false);
assert.equal(kontrolKernel.daftarkanProses({ pid: 78, generasi: '../invalid' }), false);
assert.equal(kontrolKernel.daftarkanProses({ pid: 78, generasi: 'generation-valid-0003' }), true);
assert.equal(kontrolKernel.berikan({ pid: 78, generasi: 'generation-valid-0003' }, 'filesystem.read', '/../escape'), false);
assert.equal(pembaca.memiliki({ pid: 78, generasi: 'generation-valid-0003' }, 'filesystem.read', '/'), false);
console.log('Fase 520: otoritas kernel, isolasi generasi PID, pencabutan grant, cakupan sumber daya lulus.');
