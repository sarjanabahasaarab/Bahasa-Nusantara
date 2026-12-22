/**
 * Fase 521 — integrasi otoritas kapabilitas dengan lifecycle ProcessManager.
 */
import assert from 'node:assert/strict';
import { ProcessManager } from '../../src/runtime/os/process/manager.js';

const manager = new ProcessManager(() => 0);
const proses = manager.process_create('fase-521-lifecycle');
assert.equal(manager.grant_capability(proses.pid, 'filesystem.read', '/data'), true);
assert.equal(manager.has_capability(proses.pid, 'filesystem.read', '/data/file.txt'), true);
assert.equal(manager.has_capability(proses.pid, 'filesystem.read', '/database/file.txt'), false);
assert.equal(manager.grant_capability(proses.pid, 'filesystem.read', '/data'), false);
manager.process_exit(proses.pid, 0);
assert.equal(manager.has_capability(proses.pid, 'filesystem.read', '/data/file.txt'), false);
assert.equal(manager.grant_capability(proses.pid, 'filesystem.write', '/data'), false);

const prosesPaksa = manager.process_create('fase-521-terminate');
assert.equal(manager.grant_capability(prosesPaksa.pid, 'filesystem.write', '/private'), true);
assert.equal(manager.process_terminate(prosesPaksa.pid), true);
assert.equal(manager.has_capability(prosesPaksa.pid, 'filesystem.write', '/private/a'), false);
assert.equal(manager.revoke_capability(prosesPaksa.pid, 'filesystem.write', '/private'), false);
console.log('[LULUS] Fase 521: lifecycle proses terhubung ke otoritas kapabilitas generasi.');
