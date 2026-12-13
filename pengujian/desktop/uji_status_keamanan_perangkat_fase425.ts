import { strict as assert } from 'node:assert';
import { bacaStatusKeamananPerangkat } from '../../src/desktop/settings/layanan-status-keamanan-perangkat';

const valid = {
  sukses: true,
  strongBoxFeatureAdvertised: true,
  counterReadSuccessful: false,
  observedGeneration: null,
  counterStatus: 'UNAVAILABLE',
  antiRollbackReady: false,
  status: 'INVENTORY_ONLY_ANTI_ROLLBACK_NOT_VERIFIED',
};

assert.equal(bacaStatusKeamananPerangkat(null).tersedia, false);
assert.equal(bacaStatusKeamananPerangkat({ bacaStatusKeamananPerangkat: () => 'not-json' }).tersedia, false);
const unavailable = bacaStatusKeamananPerangkat({ bacaStatusKeamananPerangkat: () => JSON.stringify(valid) });
assert.equal(unavailable.tersedia, true);
assert.equal(unavailable.antiRollbackReady, false);
assert.equal(unavailable.observedGeneration, null);

const readOnly = bacaStatusKeamananPerangkat({ bacaStatusKeamananPerangkat: () => ({
  ...valid, counterReadSuccessful: true, observedGeneration: 12, counterStatus: 'OK',
}) });
assert.equal(readOnly.tersedia, true);
assert.equal(readOnly.observedGeneration, 12);
assert.equal(readOnly.antiRollbackReady, false);

for (const invalid of [
  { ...valid, antiRollbackReady: true },
  { ...valid, observedGeneration: 5 },
  { ...valid, counterReadSuccessful: true, counterStatus: 'OK', observedGeneration: null },
  { ...valid, strongBoxFeatureAdvertised: 'yes' },
  { ...valid, observedGeneration: -1 },
]) {
  assert.equal(bacaStatusKeamananPerangkat({ bacaStatusKeamananPerangkat: () => invalid }).tersedia, false);
}
assert.equal(bacaStatusKeamananPerangkat({ bacaStatusKeamananPerangkat: () => { throw new Error('private'); } }).tersedia, false);
console.log('Fase 425 — layanan status keamanan perangkat: LULUS (9 skenario).');
